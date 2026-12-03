#pragma once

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

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <utility>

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
    BattleTopBar* topBar = nullptr;
    AnimatedRoleSprite* roleSprite = nullptr;
    AnimatedRoleSprite* enemySprite = nullptr;
    cocos2d::Label* statusLabel = nullptr;
    EndTurnButton* endTurnButton = nullptr;
    BattleHand* hand = nullptr;
    bool canReturnToMap = false;

    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
    struct BattleAnimation {
        AnimatedRoleSprite* actor;
        const char* action;
        AnimatedRoleSprite* target;
        bool targetAlive;
    };
    std::deque<BattleAnimation> animations;
    int unfinishedActions = 0;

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
        const float centerY = height / 2.0f;

        TOOLKITS::addBackground(*this, backgroundFile);

        const auto& player = battle.getPlayer();
        const auto& enemy = battle.getEnemy();
        topBar = BattleTopBar::create(player.getHealth(), credits);
        roleSprite = AnimatedRoleSprite::create(player.getSpritePath(),
                                                player.getAnimationFile());
        enemySprite = AnimatedRoleSprite::create(enemy.getSpritePath(),
                                                 enemy.getAnimationFile());
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 22);
        hand = BattleHand::create(visible.size);
        if (!topBar || !roleSprite || !enemySprite || !statusLabel || !hand) {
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
        roleSprite->setScale(0.6f);
        const float leftExtent = roleSprite->getLeftExtent();
        roleSprite->setPosition(16.0f + leftExtent * roleSprite->getScaleX(),
                                height * 0.45f);
        addChild(roleSprite, 1);

        enemySprite->setScale(0.62f);
        enemySprite->setPosition(width * 0.77f, height * 0.43f);
        constexpr float ENEMY_HP_BAR_Y_BIAS = -175.0f;
        if (!enemySprite->enableHpBar(enemy.getMaxHealth(), enemy.getHealth(),
                                     ENEMY_HP_BAR_Y_BIAS)) {
            return false;
        }
        addChild(enemySprite, 1);

        // 监听动画帧显示事件，以便在敌人攻击时触发受击动画。
        auto impactListener = cocos2d::EventListenerCustom::create(
            AnimationFrameDisplayedNotification,
            [this, &battle](cocos2d::EventCustom* event) {
                const auto* frame =
                    static_cast<cocos2d::AnimationFrame::DisplayedEventInfo*>(
                        event->getUserData());
                if (!animations.empty() &&
                    frame->target == animations.front().actor &&
                    frame->userInfo->count("impact")) {
                    playReaction(battle);
                }
            });
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(
            impactListener, this);

        statusLabel->enableShadow(cocos2d::Color4B(11, 20, 32, 255));
        statusLabel->setPosition(width * 0.53f, height * 0.63f);
        addChild(statusLabel, 2);

        canReturnToMap = static_cast<bool>(onBattleFinished);
        endTurnButton =
            EndTurnButton::create([this, &battle, onBattleFinished] {
                if (battle.isOver()) {
                    // 战斗结束后，玩家点击「继续」或「战斗奖励」按钮时触发回调。
                    if (canReturnToMap && animations.empty()) {
                        canReturnToMap = false;
                        endTurnButton->setEnabled(false);
                        onBattleFinished(battle.getPlayer().isAlive(),
                                         battle.getPlayer().getHealth());
                    }
                    return;
                }
                // 记录玩家血量和敌人意图，以便在动画播放后刷新 UI。
                const int previousHealth = battle.getPlayer().getHealth();
                const auto intent = battle.getEnemyIntent().getKind();
                battle.endTurn();
                const char* action = nullptr;
                if (intent != Intent::IntentTypeEnum::NONE) {
                    const bool attacks =
                        intent == Intent::IntentTypeEnum::ATTACK ||
                        intent == Intent::IntentTypeEnum::ATTACK_AND_DEBUFF;
                    action = attacks ? "attack" : "skill";
                }
                const auto& player = battle.getPlayer();
                queueAnimations(
                    battle, enemySprite, action,
                    player.getHealth() < previousHealth ? roleSprite : nullptr,
                    player.isAlive());
                refresh(battle);
            });
        if (!endTurnButton) {
            return false;
        }
        endTurnButton->setPosition({width - 74.0f, 72.0f});
        addChild(endTurnButton, 2);
        addChild(hand, 2);
        refresh(battle);
        return true;
    }

    /**
     * @brief 刷新 BattleView 的显示内容。
     * @param battle 当前的战斗对象。
     */
    void refresh(Battle& battle) {
        const auto& player = battle.getPlayer();
        const auto& enemy = battle.getEnemy();
        const bool battleOver = battle.isOver();
        topBar->setHealth(player.getHealth());
        enemySprite->updateHpBar(enemy.getHealth());
        endTurnButton->setEnabled(!battleOver ||
                                  (canReturnToMap && animations.empty()));
        if (battleOver && canReturnToMap) {
            endTurnButton->showBattleResult(player.isAlive());
        }

        std::string status = "算力 " + std::to_string(player.getEnergy()) +
                             "    格挡 " + std::to_string(player.getBlock()) +
                             "\n" + enemy.getName() + "  " +
                             std::to_string(enemy.getHealth()) + "/" +
                             std::to_string(enemy.getMaxHealth());
        if (enemy.getBlock() > 0) {
            status += "    格挡 " + std::to_string(enemy.getBlock());
        }
        if (battleOver) {
            status += player.isAlive() ? "\n战斗胜利" : "\n战斗失败";
        } else {
            status += "\n敌方意图：" + battle.getEnemyIntent().describe();
        }
        statusLabel->setString(status);

        // 刷新手牌区域
        hand->refresh(battle, [this, &battle](std::size_t handIndex,
                                              CardEffectEnum effect) {
            const auto& enemy = battle.getEnemy();
            const int previousHealth = enemy.getHealth();
            if (!battle.tryPlayCard(handIndex)) {
                return;
            }
            queueAnimations(
                battle, roleSprite,
                effect == CardEffectEnum::DAMAGE ? "attack" : "skill",
                enemy.getHealth() < previousHealth ? enemySprite : nullptr,
                enemy.isAlive());
            refresh(battle);
        });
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
        const auto& [actor, action, target, targetAlive] = animations.front();
        // 出手和受击可以重叠，两边都收招后才能播放下一次出牌。
        unfinishedActions = target ? 2 : 1;
        const auto finishActor = [this, &battle] {
            // 旧图集、静态立绘或没有命中标记的技能仍能触发受击。
            playReaction(battle);
            finishAction(battle);
        };
        if (!action || !actor->playAnimation(action, Playback::ONCE_THEN_IDLE,
                                             1.0f, finishActor)) {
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
        }
    }
};
