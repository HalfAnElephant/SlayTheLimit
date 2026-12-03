#pragma once

#include "2d/CCDrawNode.h"
#include "2d/CCLayer.h"
#include "components/AnimatedRoleSprite.h"
#include "components/BattleHand.h"
#include "components/BattleTopbar.h"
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
        const cocos2d::Rect& visible,
        const char* backgroundFile,
        int credits = 0,
        const std::function<void(bool, int)>& onBattleFinished = {},
        const std::function<void(int)>& showMap = {}) {
        // 此处开始
        std::unique_ptr<BattleView> view(new BattleView);
        if (!view->initialize(battle, visible, backgroundFile, credits,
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
    };

    BattleTopBar* topBar = nullptr;
    AnimatedRoleSprite* roleSprite = nullptr;
    cocos2d::Label* statusLabel = nullptr;
    cocos2d::ui::Button* endTurnButton = nullptr;
    BattleHand* hand = nullptr;
    bool canReturnToMap = false;

    // 场上所有敌人，按站位号从小到大（0 号位在主位）。
    std::vector<EnemyWidget> enemyWidgets;

    // 当前锁定的目标下标。攻击牌打的就是它。
    int selectedTarget = 0;

    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
    struct RoleAnimation {
        AnimatedRoleSprite* sprite;
        const char* name;
        Playback playback;
    };
    std::deque<RoleAnimation> animations;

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
     * @param visible 可见区域的矩形。
     * @return 如果初始化成功，返回 true；否则返回 false。
     */
    bool initialize(Battle& battle,
                    const cocos2d::Rect& visible,
                    const char* backgroundFile,
                    int credits,
                    const std::function<void(bool, int)>& onBattleFinished,
                    const std::function<void(int)>& showMap) {
        if (!Node::init()) {
            return false;
        }

        setPosition(visible.origin.x, visible.origin.y);
        setContentSize(visible.size);
        const auto [width, height] = visible.size;

        TOOLKITS::addBackground(*this, backgroundFile);

        const auto& player = battle.getPlayer();
        topBar = BattleTopBar::create(player.getHealth(), credits);
        roleSprite = AnimatedRoleSprite::create(
            player.getSpritePath(), player.getAnimationFile(), 1.5f);
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 22);
        hand = BattleHand::create(visible.size);
        if (!topBar || !roleSprite || !statusLabel || !hand) {
            return false;
        }
        if (!buildEnemyWidgets(battle, visible)) {
            return false;
        }

        topBar->setAnchorPoint({0.0f, 1.0f});
        topBar->setPosition(0.0f, height);
        addChild(topBar, 10);

        if (showMap) {
            const auto openMap = [&battle, showMap] {
                showMap(battle.getPlayer().getHealth());
            };
            if (!TOOLKITS::addTextButton(*this, "路线图 [M]",
                                         {width - 69.0f, height - 24.0f}, 17,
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

        // 管理角色
        roleSprite->setScale(0.8f);
        const float leftExtent = roleSprite->getAnchorPointInPoints().x -
                                 roleSprite->getOffsetPosition().x;
        roleSprite->setPosition(16.0f + leftExtent * roleSprite->getScaleX(),
                                height * 0.60f);
        addChild(roleSprite, 1);

        // 玩家状态放左上角，给敌人那一列让出位置。
        statusLabel->enableShadow(cocos2d::Color4B(11, 20, 32, 255));
        statusLabel->setAnchorPoint({0.0f, 0.5f});
        statusLabel->setPosition(width * 0.30f, height * 0.74f);
        addChild(statusLabel, 2);

        canReturnToMap = static_cast<bool>(onBattleFinished);
        endTurnButton = TOOLKITS::addTextButton(
            *this, "结束回合", {width - 74.0f, 72.0f}, 20,
            [this, &battle, onBattleFinished] {
                if (battle.isOver()) {
                    if (canReturnToMap && animations.empty()) {
                        canReturnToMap = false;
                        endTurnButton->setEnabled(false);
                        onBattleFinished(battle.getPlayer().isAlive(),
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
                    actions.emplace_back(i,
                                         isAttackIntent(kind) ? "attack" : "skill");
                }

                const int previousHealth = battle.getPlayer().getHealth();
                battle.endTurn();

                // 多敌人时每只出手的怪各播一次，最后玩家挨打播一次。
                const bool wasIdle = animations.empty();
                for (const auto& [index, action] : actions) {
                    if (index >= 0 &&
                        index < static_cast<int>(enemyWidgets.size())) {
                        animations.push_back({enemyWidgets[index].sprite, action,
                                              Playback::ONCE_THEN_IDLE});
                    }
                }
                const auto& player = battle.getPlayer();
                if (player.getHealth() < previousHealth) {
                    animations.push_back(
                        {roleSprite, player.isAlive() ? "hurt" : "die",
                         player.isAlive() ? Playback::ONCE_THEN_IDLE
                                          : Playback::ONCE});
                }
                if (wasIdle) {
                    playNextAnimation(battle);
                }
                refresh(battle);
            },
            2);
        if (!endTurnButton) {
            return false;
        }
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
    bool buildEnemyWidgets(Battle& battle, const cocos2d::Rect& visible) {
        const float width = visible.size.width;
        const float height = visible.size.height;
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
        const float fontSize = count <= 1 ? 22.0f : 16.0f;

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
            sprite->setScale(scale);
            sprite->setPosition(x, centerY);
            addChild(sprite, 1);

            // 文字放在立绘下方。立绘高度随图片变，所以按包围盒算，
            // 再兜一个下限，别掉进手牌区。
            const float spriteHeight = sprite->getContentSize().height * scale;
            const float labelY =
                std::max(118.0f, centerY - spriteHeight * 0.5f - 26.0f);

            auto* label =
                cocos2d::Label::createWithSystemFont("", "Arial", fontSize);
            label->enableShadow(cocos2d::Color4B(11, 20, 32, 255));
            label->setPosition(x, labelY);
            addChild(label, 2);

            // 选中标记：一个朝下的小三角，只有当前目标那个可见。
            auto* marker = cocos2d::DrawNode::create();
            const cocos2d::Vec2 triangle[] = {{-9.0f, 0.0f},
                                              {9.0f, 0.0f},
                                              {0.0f, -13.0f}};
            marker->drawSolidPoly(triangle, 3,
                                  cocos2d::Color4F(1.0f, 0.84f, 0.28f, 1.0f));
            marker->setPosition(x, labelY + 34.0f);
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

            enemyWidgets.push_back({i, sprite, label, marker});
        }
        return true;
    }

    /**
     * @brief 刷新 BattleView 的显示内容。
     * @param battle 当前的战斗对象。
     */
    void refresh(Battle& battle) {
        const auto& player = battle.getPlayer();
        const bool battleOver = battle.isOver();
        topBar->setHealth(player.getHealth());
        endTurnButton->setEnabled(!battleOver ||
                                  (canReturnToMap && animations.empty()));
        if (battleOver && canReturnToMap) {
            endTurnButton->setTitleText(player.isAlive() ? "战斗奖励" : "继续");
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
        if (battleOver) {
            status += player.isAlive() ? "\n战斗胜利" : "\n战斗失败";
        }
        statusLabel->setString(status);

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

    void queueAnimations(Battle& battle,
                         AnimatedRoleSprite* actor,
                         const char* action,
                         AnimatedRoleSprite* target,
                         bool targetAlive) {
        const bool wasIdle = animations.empty();
        if (action) {
            animations.push_back({actor, action, Playback::ONCE_THEN_IDLE});
        }
        if (target) {
            animations.push_back(
                {target, targetAlive ? "hurt" : "die",
                 targetAlive ? Playback::ONCE_THEN_IDLE : Playback::ONCE});
        }
        if (wasIdle) {
            playNextAnimation(battle);
        }
    }

    void playNextAnimation(Battle& battle) {
        while (!animations.empty()) {
            const auto& [sprite, name, playback] = animations.front();
            if (sprite->playAnimation(name, playback, 1.0f, [this, &battle] {
                    animations.pop_front();
                    playNextAnimation(battle);
                })) {
                return;
            }
            animations.pop_front();
        }
        if (battle.isOver()) {
            endTurnButton->setEnabled(canReturnToMap);
        }
    }
};
