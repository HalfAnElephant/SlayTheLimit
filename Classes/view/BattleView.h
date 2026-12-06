#pragma once

#include "2d/CCDrawNode.h"
#include "2d/CCAnimation.h"
#include "2d/CCLayer.h"
#include "base/CCEventListenerCustom.h"
#include "components/AnimatedRoleSprite.h"
#include "components/BattleHand.h"
#include "components/BattleTopbar.h"
#include "components/EndTurnButton.h"
#include "components/ToolKits.h"
#include "core/battle/Battle.h"
#include "ui/CocosGUI.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class BattleView : public cocos2d::Node {
   public:
    static BattleView* create(
        Battle& battle,
        const cocos2d::Size& size,
        const char* backgroundFile,
        int credits = 0,
        const std::function<void(bool, int)>& onBattleFinished = {},
        const std::function<void(int)>& showMap = {}) {
        // 此处开始
        std::unique_ptr<BattleView> view(new BattleView);
        if (!view->initialize(battle, size, backgroundFile, credits,
                              onBattleFinished, showMap)) {
            return nullptr;
        }
        view->autorelease();
        return view.release();
    }

   private:
    /** @brief 一只敌人在界面上的一整套东西：立绘、文字、选中标记。
     *
     *  index 就是 battle.getEnemies() 的下标。enemyWidgets 按 index 升序建，
     *  所以 enemyWidgets[i].index == i，可以直接拿 index 当下标用。
     */
    struct EnemyWidget {
        int index = 0;
        AnimatedRoleSprite* sprite = nullptr;
        cocos2d::Label* label = nullptr;
        cocos2d::DrawNode* marker = nullptr;
        // 接点击的透明层。存下来是为了重建时能一起删掉——
        // 召唤会让敌人数量变化，界面必须整体重排。
        cocos2d::ui::Layout* hit = nullptr;
    };

    BattleTopBar* topBar = nullptr;
    AnimatedRoleSprite* roleSprite = nullptr;
    cocos2d::Label* statusLabel = nullptr;
    EndTurnButton* endTurnButton = nullptr;
    BattleHand* hand = nullptr;
    bool canReturnToMap = false;

    // 场上所有敌人，按站位号从小到大（0 号位在主位）。
    std::vector<EnemyWidget> enemyWidgets;

    // 上次重建立绘时战场的阵容版本号。
    // 只比数量是不够的：「尸体被召唤物顶替」时数量不变，但立绘必须换人。
    int lastEnemyGeneration = -1;

    // 战斗结束后的回调。原来是「结束回合」lambda 的捕获项，
    // 现在结束回合抽成了成员函数，捕获项就得有个落脚的地方。
    std::function<void(bool, int)> onBattleFinishedCallback;

    // 当前锁定的目标下标。攻击牌打的就是它。
    int selectedTarget = 0;

    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
    struct BattleAnimation {
        AnimatedRoleSprite* actor;
        const char* action;
        AnimatedRoleSprite* target;
        bool targetAlive;
        Playback actorPlayback = Playback::ONCE_THEN_IDLE;
    };
    std::deque<BattleAnimation> animations;
    int unfinishedActions = 0;

    /** @brief 这个意图会不会打到玩家。
     *  只影响播哪个动画：攻击播 attack，其余播 skill。
     */
    static bool isAttackIntent(Intent::IntentTypeEnum kind) {
        return kind == Intent::IntentTypeEnum::ATTACK ||
               kind == Intent::IntentTypeEnum::ATTACK_AND_DEBUFF ||
               kind == Intent::IntentTypeEnum::ATTACK_AND_BUFF ||
               kind == Intent::IntentTypeEnum::ATTACK_AND_ADD_CARD;
    }

    /**
     * @brief 初始化 BattleView。
     * @param battle 当前的战斗对象。
     * @param size 场景的设计尺寸。
     * @return 如果初始化成功，返回 true；否则返回 false。
     */
    bool initialize(Battle& battle,
                    const cocos2d::Size& size,
                    const char* backgroundFile,
                    int credits,
                    const std::function<void(bool, int)>& onBattleFinished,
                    const std::function<void(int)>& showMap) {
        if (!Node::init()) {
            return false;
        }

        setContentSize(size);
        const auto& [width, height] = size;

        TOOLKITS::addBackground(*this, backgroundFile);

        const auto& player = battle.getPlayer();
        topBar = BattleTopBar::create(player.getHealth(), credits);
        roleSprite = AnimatedRoleSprite::create(
            player.getSpritePath(), player.getAnimationFile(), 1.5f);
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 33);
        hand = BattleHand::create(size);
        if (!topBar || !roleSprite || !statusLabel || !hand) {
            return false;
        }
        if (!buildEnemyWidgets(battle, size)) {
            return false;
        }

        topBar->setAnchorPoint({0.0f, 1.0f});
        topBar->setPosition(0.0f, height);
        addChild(topBar, 10);

        // 显示路线图按钮和快捷键 M，前提是提供了 showMap 回调函数。
        if (showMap) {
            const auto openMap = [&battle, showMap] {
                showMap(battle.getPlayer().getHealth());
            };
            if (!TOOLKITS::addTextButton(*this, "路线图 [M]",
                                         {width - 103.5f, height - 36.0f}, 25.5f,
                                         openMap, 11)) {
                return false;
            }
            auto keyboard = cocos2d::EventListenerKeyboard::create();
            keyboard->onKeyPressed = [openMap](
                                         cocos2d::EventKeyboard::KeyCode key,
                                         cocos2d::Event*) {
                if (key == cocos2d::EventKeyboard::KeyCode::KEY_M) {
                    openMap();
                }
            };
            getEventDispatcher()->addEventListenerWithSceneGraphPriority(
                keyboard, this);
        }

        // ===== 调试作弊：按 K 直接判定战斗胜利 =====
        // 走的是「战斗奖励」按钮背后同一段收尾逻辑，但绕开了按钮本身的可用性判断。
        //
        // 为什么不把敌人血量清零：那样要经过 refresh()，而结束回合按钮的可用性
        // 由 `canReturnToMap && animations.empty()` 把关，finishPlayerTurn 里也有
        // 同样的判断。只要按键时还有动画在播，按钮就会停在禁用状态，点不动。
        // 直接调回调则完全不碰战斗状态和动画队列，也就没有这类时序问题。
        //
        // 正式发布前删除本段即可，不牵连任何现有代码。
        auto cheatListener = cocos2d::EventListenerKeyboard::create();
        cheatListener->onKeyPressed = [this, &battle](
                                          cocos2d::EventKeyboard::KeyCode key,
                                          cocos2d::Event*) {
            if (key != cocos2d::EventKeyboard::KeyCode::KEY_K) {
                return;
            }
            // 没有结算回调，或战斗已经结束，都不处理，避免重复结算。
            if (!canReturnToMap || battle.isOver()) {
                return;
            }
            // 与 finishPlayerTurn 里「战斗结束」分支保持一致的收尾：
            // 先关掉回调开关再触发，防止连按 K 触发两次结算。
            canReturnToMap = false;
            endTurnButton->setEnabled(false);
            onBattleFinishedCallback(true, battle.getPlayer().getHealth());
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(
            cheatListener, this);

        // 管理角色
        roleSprite->setScale(0.6f);
        const float leftExtent = roleSprite->getLeftExtent();
        roleSprite->setPosition(24.0f + leftExtent * roleSprite->getScaleX(),
                                height * 0.45f);
        addChild(roleSprite, 1);

        // 监听动画帧显示事件，以便在敌人攻击时触发受击动画。
        auto impactListener = cocos2d::EventListenerCustom::create(
            AnimationFrameDisplayedNotification,
            [this, &battle](cocos2d::EventCustom* event) {
                const auto* frame =
                    static_cast<cocos2d::AnimationFrame::DisplayedEventInfo*>(
                        event->getUserData());
                if (frame && frame->userInfo && !animations.empty() &&
                    frame->target == animations.front().actor &&
                    frame->userInfo->count("impact")) {
                    playReaction(battle);
                }
            });
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(
            impactListener, this);

        // 玩家状态放左上角，给敌人那一列让出位置。
        statusLabel->enableShadow(cocos2d::Color4B(11, 20, 32, 255),
                                  {3.0f, -3.0f});
        statusLabel->setAnchorPoint({0.0f, 0.5f});
        statusLabel->setPosition(width * 0.30f, height * 0.74f);
        addChild(statusLabel, 2);

        canReturnToMap = static_cast<bool>(onBattleFinished);
        onBattleFinishedCallback = onBattleFinished;
        endTurnButton =
            EndTurnButton::create([this, &battle] { finishPlayerTurn(battle); });
        if (!endTurnButton) {
            return false;
        }
        endTurnButton->setPosition({width - 111.0f, 108.0f});
        addChild(endTurnButton, 2);
        addChild(hand, 2);
        refresh(battle);
        return true;
    }

    /**
     * @brief 按遭遇表里的编队摆敌人。
     *
     * 站位号决定横向位置：**0 号位（主位）排最右**，站位号越大越靠左。
     * 所以敌人是从右往左读的，玩家在左边，主位离玩家最远。
     */
    bool buildEnemyWidgets(Battle& battle, const cocos2d::Size& size) {
        const auto& [width, height] = size;
        const int count = battle.getEnemyCount();
        if (count <= 0) {
            return false;
        }

        // 敌人占右半边：0.56w 到 0.94w。
        const float left = width * 0.56f;
        const float right = width * 0.94f;
        const float centerY = height * 0.44f;
        // 人多了就缩小，三只并排也不重叠。
        const float scale = count <= 1 ? 0.62f : (count == 2 ? 0.54f : 0.46f);
        const float fontSize = count <= 1 ? 33.0f : 24.0f;
        constexpr float ENEMY_HP_BAR_Y_BIAS = -262.5f;

        for (int i = 0; i < count; ++i) {
            const auto& enemy = battle.getEnemyAt(i);

            // 主位在最右：i == 0 时 x == right。
            const float x =
                count == 1
                    ? (left + right) * 0.5f
                    : right - (right - left) * static_cast<float>(i) /
                                  static_cast<float>(count - 1);

            auto* sprite = AnimatedRoleSprite::create(enemy.getSpritePath(),
                                                      enemy.getAnimationFile());
            if (!sprite) {
                // 立绘还没画的怪，用比特啃咬虫兜底。
                // 直接 return false 会让整场战斗打不开，比占位图糟得多。
                sprite = AnimatedRoleSprite::create(
                    "characters/enemies/noise_overgrowth/BitNibbler/portrait.png",
                    "");
            }
            if (!sprite) {
                return false;
            }
            if (!sprite->enableHpBar(enemy.getMaxHealth(), enemy.getHealth(),
                                     ENEMY_HP_BAR_Y_BIAS)) {
                return false;
            }
            sprite->setScale(scale);
            sprite->setPosition(x, centerY);
            addChild(sprite, 1);

            // 文字放在立绘下方。立绘高度随图片变，所以按包围盒算，
            // 再兜一个下限，别掉进手牌区。
            const float spriteHeight = sprite->getContentSize().height * scale;
            const float labelY =
                std::max(177.0f, centerY - spriteHeight * 0.5f - 39.0f);

            auto* label =
                cocos2d::Label::createWithSystemFont("", "Arial", fontSize);
            label->enableShadow(cocos2d::Color4B(11, 20, 32, 255),
                                {3.0f, -3.0f});
            label->setPosition(x, labelY);
            addChild(label, 2);

            // 选中标记：一个朝下的小三角，只有当前目标那个可见。
            auto* marker = cocos2d::DrawNode::create();
            const cocos2d::Vec2 triangle[] = {{-13.5f, 0.0f},
                                              {13.5f, 0.0f},
                                              {0.0f, -19.5f}};
            marker->drawSolidPoly(triangle, 3,
                                  cocos2d::Color4F(1.0f, 0.84f, 0.28f, 1.0f));
            marker->setPosition(x, labelY + 51.0f);
            addChild(marker, 3);

            // 点击立绘 = 选目标。用一层透明的 Layout 接点击，
            // 不直接给 Sprite 加监听，免得和手牌的 hover 监听抢事件。
            auto* hit = cocos2d::ui::Layout::create();
            hit->setContentSize({sprite->getContentSize().width * scale,
                                 sprite->getContentSize().height * scale});
            hit->setAnchorPoint({0.5f, 0.5f});
            hit->setPosition(cocos2d::Vec2(x, centerY));
            hit->setTouchEnabled(true);
            hit->addClickEventListener([this, &battle, i](cocos2d::Ref*) {
                selectedTarget = i;
                refresh(battle);
            });
            addChild(hit, 5);

            enemyWidgets.push_back({i, sprite, label, marker, hit});
        }
        return true;
    }

    /** @brief 拆掉现有的敌人界面。
     *
     *  召唤会让敌人数量变化，而站位是按数量均分的，
     *  所以不能只补一个新的——所有立绘都要重新排布。
     */
    void destroyEnemyWidgets() {
        for (const EnemyWidget& widget : enemyWidgets) {
            if (widget.sprite) widget.sprite->removeFromParent();
            if (widget.label) widget.label->removeFromParent();
            if (widget.marker) widget.marker->removeFromParent();
            if (widget.hit) widget.hit->removeFromParent();
        }
        enemyWidgets.clear();
    }

    /**
     * @brief 刷新 BattleView 的显示内容。
     * @param battle 当前的战斗对象。
     */
    void refresh(Battle& battle) {
        const auto& player = battle.getPlayer();
        const bool battleOver = battle.isOver();
        topBar->setHealth(player.getHealth());

        // 敌人阵容变了就整体重排界面：数量变化（召唤、爪牙复活），
        // 或者「尸体被召唤物顶替」——后者数量不变，只能靠版本号发现。
        // 站位是按数量均分的，只补一个新立绘会让位置全错。
        if (battle.getEnemyCount() != static_cast<int>(enemyWidgets.size()) ||
            battle.getEnemyGeneration() != lastEnemyGeneration) {
            lastEnemyGeneration = battle.getEnemyGeneration();
            destroyEnemyWidgets();
            if (!buildEnemyWidgets(battle, getContentSize())) {
                return;
            }
        }

        endTurnButton->setEnabled(!battleOver ||
                                  (canReturnToMap && animations.empty()));
        if (battleOver && canReturnToMap) {
            endTurnButton->showBattleResult(player.isAlive());
        }

        const int count = battle.getEnemyCount();
        if (count > 0 &&
            (selectedTarget < 0 || selectedTarget >= count ||
             !battle.getEnemyAt(selectedTarget).isAlive())) {
            // 目标倒下了就自动转移：优先还活着的非爪牙，
            // 没有非爪牙了再退而求其次找活着的爪牙。
            int fallback = -1;
            for (int i = 0; i < count && fallback < 0; ++i) {
                const auto& foe = battle.getEnemyAt(i);
                if (foe.isAlive() && !foe.isMinion()) {
                    fallback = i;
                }
            }
            for (int i = 0; i < count && fallback < 0; ++i) {
                if (battle.getEnemyAt(i).isAlive()) {
                    fallback = i;
                }
            }
            selectedTarget = fallback < 0 ? 0 : fallback;
        }

        for (const EnemyWidget& widget : enemyWidgets) {
            const auto& foe = battle.getEnemyAt(widget.index);
            widget.sprite->updateHpBar(foe.getHealth());
            std::string text = foe.getName();
            if (foe.isMinion()) {
                text += "·爪牙";  // 打掉爪牙不算赢，标出来省得玩家误会
            }
            text += "  " + std::to_string(foe.getHealth()) + "/" +
                    std::to_string(foe.getMaxHealth());
            if (!foe.isAlive()) {
                text += "\n已倒下";
            } else if (!battleOver) {
                text += "\n" + foe.getCurrentIntent().describe();
            }
            widget.label->setString(text);
            widget.label->setOpacity(foe.isAlive() ? 255 : 110);
            widget.marker->setVisible(widget.index == selectedTarget &&
                                      foe.isAlive() && !battleOver);
        }

        std::string status = "算力 " + std::to_string(player.getEnergy()) +
                             "    格挡 " + std::to_string(player.getBlock());
        // 昏眩生效时手牌会全部变灰，这里说明原因——
        // 否则玩家会以为是算力不够，怎么等也等不回来。
        // 换行而不是接在后面：这一行很长，接上去会横向盖住敌人那半边。
        // 只在生效时出现，不是常驻的 buff 条。
        if (!battleOver && player.hasBuff(BuffTypeEnum::DAZE)) {
            status += "\n昏眩：本回合只能打出 1 张牌";
        }
        if (battleOver) {
            status += player.isAlive() ? "\n战斗胜利" : "\n战斗失败";
        }
        statusLabel->setString(status);

        // 刷新手牌区域
        hand->refresh(battle, [this, &battle](std::size_t handIndex,
                                              CardTypeEnum type) {
            const int target = selectedTarget;
            if (target < 0 || target >= battle.getEnemyCount()) {
                return;
            }
            const auto& foe = battle.getEnemyAt(target);
            const int previousHealth = foe.getHealth();
            if (!battle.tryPlayCard(handIndex, target)) {
                return;
            }
            queueAnimations(
                battle, roleSprite,
                type == CardTypeEnum::ATTACK ? "attack" : "skill",
                foe.getHealth() < previousHealth ? enemyWidgets[target].sprite
                                                : nullptr,
                foe.isAlive());
            refresh(battle);
        });
    }

    /** @brief 结束玩家回合：执行敌人意图，并把该播的动画排进队列。
     *
     *  原来这段是「结束回合」按钮的 lambda。抽成成员函数是为了让昏眩能复用：
     *  打完那张被允许的牌、动画一播完，就自动走这条路，
     *  和玩家亲手点按钮完全等价——包括战斗结束后的「继续」处理。
     */
    void finishPlayerTurn(Battle& battle) {
        if (battle.isOver()) {
            // 战斗结束后，玩家点击「继续」或「战斗奖励」按钮时触发回调。
            if (canReturnToMap && animations.empty()) {
                canReturnToMap = false;
                endTurnButton->setEnabled(false);
                onBattleFinishedCallback(battle.getPlayer().isAlive(),
                                         battle.getPlayer().getHealth());
            }
            return;
        }

        // 先把每个敌人这回合要做什么记下来：
        // endTurn() 执行完意图就被清空了，事后再读就什么都没有。
        std::vector<std::pair<int, const char*>> actions;
        for (int i = 0; i < battle.getEnemyCount(); ++i) {
            const auto& foe = battle.getEnemyAt(i);
            if (!foe.isAlive()) {
                continue;
            }
            const auto kind = foe.getCurrentIntent().getKind();
            if (kind == Intent::IntentTypeEnum::NONE) {
                continue;
            }
            actions.emplace_back(i, isAttackIntent(kind) ? "attack" : "skill");
        }

        const int previousHealth = battle.getPlayer().getHealth();
        battle.endTurn();
        const bool wasIdle = animations.empty();
        const auto& player = battle.getPlayer();
        bool playerReactionQueued = false;
        for (const auto& [index, action] : actions) {
            if (index >= 0 && index < static_cast<int>(enemyWidgets.size())) {
                AnimatedRoleSprite* target = nullptr;
                if (!playerReactionQueued &&
                    player.getHealth() < previousHealth) {
                    target = roleSprite;
                    playerReactionQueued = true;
                }
                animations.push_back({enemyWidgets[index].sprite, action, target,
                                      player.isAlive()});
            }
        }
        if (!playerReactionQueued && player.getHealth() < previousHealth) {
            animations.push_back(
                {roleSprite, player.isAlive() ? "hurt" : "die", nullptr,
                 player.isAlive(),
                 player.isAlive() ? Playback::ONCE_THEN_IDLE : Playback::ONCE});
        }
        if (wasIdle && !animations.empty()) {
            playNextAnimation(battle);
        }
        refresh(battle);
    }

    /** @brief 这一回合是不是该被昏眩强制收尾了。
     *
     *  条件是「昏眩还在」且「已经打满允许的张数」。
     *  只在这张牌的动画全部播完之后才问，所以玩家总能先看到
     *  自己这一下的结果（伤害数字、敌人倒下），再进入敌方阶段。
     */
    bool shouldAutoEndTurn(const Battle& battle) const {
        if (!battle.getPlayer().hasBuff(BuffTypeEnum::DAZE)) {
            return false;
        }
        return battle.getCardsPlayedThisTurn() >= Battle::DAZE_CARD_LIMIT;
    }

    void queueAnimations(Battle& battle,
                         AnimatedRoleSprite* actor,
                         const char* action,
                         AnimatedRoleSprite* target,
                         bool targetAlive) {
        const bool wasIdle = animations.empty();
        animations.push_back({actor, action, target, targetAlive});
        if (wasIdle) {
            playNextAnimation(battle);
        }
    }

    void playNextAnimation(Battle& battle) {
        const auto& [actor, action, target, targetAlive, actorPlayback] =
            animations.front();
        // 出手和受击可以重叠，两边都收招后才能播放下一次出牌。
        unfinishedActions = target ? 2 : 1;
        const auto finishActor = [this, &battle] {
            // 旧图集、静态立绘或没有命中标记的技能仍能触发受击。
            playReaction(battle);
            finishAction(battle);
        };
        if (!action || !actor->playAnimation(action, actorPlayback, 1.0f,
                                             finishActor)) {
            finishActor();
        }
    }

    void playReaction(Battle& battle) {
        auto& animation = animations.front();
        auto* target = std::exchange(animation.target, nullptr);
        if (!target) {
            return;
        }
        const bool alive = animation.targetAlive;
        if (!target->playAnimation(
                alive ? "hurt" : "die",
                alive ? Playback::ONCE_THEN_IDLE : Playback::ONCE, 1.0f,
                [this, &battle] { finishAction(battle); })) {
            finishAction(battle);
        }
    }

    void finishAction(Battle& battle) {
        CCASSERT(unfinishedActions > 0, "Battle animation completed twice");
        if (--unfinishedActions > 0) {
            return;
        }
        animations.pop_front();
        if (!animations.empty()) {
            playNextAnimation(battle);
        } else if (battle.isOver()) {
            endTurnButton->setEnabled(canReturnToMap);
        } else if (shouldAutoEndTurn(battle)) {
            // 昏眩：这张牌打出去，这一回合就结束了。
            //
            // 必须等动画播完再收尾。如果在 tryPlayCard 里直接 endTurn()，
            // 敌人动作会先于玩家的攻击动画执行——玩家看到的是
            // 「我还没打出去，血却先少了」。
            //
            // 这里 animations 已经空了，finishPlayerTurn 会重新排队敌方动作，
            // 和玩家亲手点「结束回合」走的是同一条路。
            finishPlayerTurn(battle);
        }
    }
};
