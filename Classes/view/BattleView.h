#pragma once

#include "2d/CCLayer.h"
#include "components/AnimatedRoleSprite.h"
#include "components/BattleHand.h"
#include "components/BattleTopbar.h"
#include "components/HpBar.h"
#include "components/ToolKits.h"
#include "core/battle/Battle.h"
#include "ui/CocosGUI.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <string>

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
    cocos2d::ui::Button* endTurnButton = nullptr;
    HpBar* enemyHpBar = nullptr;
    BattleHand* hand = nullptr;
    bool canReturnToMap = false;

    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
    struct RoleAnimation {
        AnimatedRoleSprite* sprite;
        const char* name;
        Playback playback;
    };
    std::deque<RoleAnimation> animations;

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
        roleSprite = AnimatedRoleSprite::create(
            player.getSpritePath(), player.getAnimationFile(), 1.5f);
        enemySprite = AnimatedRoleSprite::create(enemy.getSpritePath(),
                                                 enemy.getAnimationFile());
        enemyHpBar = HpBar::create(enemy.getMaxHealth(), enemy.getHealth());
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 22);
        hand = BattleHand::create(visible.size);
        if (!topBar || !roleSprite || !enemySprite || !enemyHpBar ||
            !statusLabel || !hand) {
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

        enemySprite->setScale(0.62f);
        enemySprite->setPosition(width * 0.77f, height * 0.43f);
        addChild(enemySprite, 1);
        enemyHpBar->setPosition(enemySprite->getPositionX(), height * 0.28f);
        addChild(enemyHpBar, 2);

        statusLabel->enableShadow(cocos2d::Color4B(11, 20, 32, 255));
        statusLabel->setPosition(width * 0.53f, height * 0.63f);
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
                const int previousHealth = battle.getPlayer().getHealth();
                const auto intent = battle.getEnemyIntent().getKind();
                battle.endTurn();
                const char* action = nullptr;
                if (intent != Intent::IntentTypeEnum::NONE) {
                    action = intent == Intent::IntentTypeEnum::ATTACK ? "attack"
                                                                      : "skill";
                }
                const auto& player = battle.getPlayer();
                queueAnimations(
                    battle, enemySprite, action,
                    player.getHealth() < previousHealth ? roleSprite : nullptr,
                    player.isAlive());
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
     * @brief 刷新 BattleView 的显示内容。
     * @param battle 当前的战斗对象。
     */
    void refresh(Battle& battle) {
        const auto& player = battle.getPlayer();
        const auto& enemy = battle.getEnemy();
        const bool battleOver = battle.isOver();
        topBar->setHealth(player.getHealth());
        enemyHpBar->updateHealth(enemy.getHealth());
        endTurnButton->setEnabled(!battleOver ||
                                  (canReturnToMap && animations.empty()));
        if (battleOver && canReturnToMap) {
            endTurnButton->setTitleText(player.isAlive() ? "战斗奖励" : "继续");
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
