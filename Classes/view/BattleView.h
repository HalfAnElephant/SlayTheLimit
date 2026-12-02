#pragma once

#include "2d/CCLayer.h"
#include "components/AnimatedRoleSprite.h"
#include "components/BattleTopbar.h"
#include "components/CardButton.h"
#include "core/battle/Battle.h"
#include "ui/CocosGUI.h"

#include <algorithm>
#include <cstddef>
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
    cocos2d::Node* handNode = nullptr;
    bool canReturnToMap = false;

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

        // 添加背景
        // auto background = cocos2d::Sprite::create(backgroundFile);
        // if (!background) {
        //     return false;
        // }
        // const auto backgroundSize = background->getContentSize();
        // background->setScale(std::max(width / backgroundSize.width,
        //                               height / backgroundSize.height));
        // background->setPosition(width / 2.0f, centerY);
        // addChild(background, -1);

        addBackground(*this, backgroundFile);

        const auto& player = battle.getPlayer();
        const auto& enemy = battle.getEnemy();
        topBar = BattleTopBar::create(player.getHealth(), credits);
        roleSprite = AnimatedRoleSprite::create(
            player.getSpritePath(), player.getAnimationFile(), 1.5f);
        enemySprite = AnimatedRoleSprite::create(enemy.getSpritePath(),
                                                 enemy.getAnimationFile());
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 22);
        handNode = cocos2d::Node::create();
        if (!topBar || !roleSprite || !enemySprite || !statusLabel ||
            !handNode) {
            return false;
        }
        topBar->setAnchorPoint({0.0f, 1.0f});
        topBar->setPosition(0.0f, height);
        addChild(topBar, 10);

        if (showMap) {
            const auto openMap = [&battle, showMap] {
                showMap(battle.getPlayer().getHealth());
            };
            if (!addTextButton(*this, "路线图 [M]",
                               {width - 69.0f, height - 24.0f}, 17, openMap, 11)) {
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

        statusLabel->enableShadow(cocos2d::Color4B(11, 20, 32, 255));
        statusLabel->setPosition(width * 0.53f, height * 0.63f);
        addChild(statusLabel, 2);

        canReturnToMap = static_cast<bool>(onBattleFinished);
        endTurnButton = addTextButton(
            *this, "结束回合", {width - 74.0f, 72.0f}, 20,
            [this, &battle, onBattleFinished] {
                if (battle.isOver()) {
                    if (canReturnToMap) {
                        canReturnToMap = false;
                        endTurnButton->setEnabled(false);
                        onBattleFinished(battle.getPlayer().isAlive(),
                                         battle.getPlayer().getHealth());
                    }
                    return;
                }
                using Playback = AnimatedRoleSprite::PlaybackModeEnum;
                const int previousHealth = battle.getPlayer().getHealth();
                const auto intent = battle.getEnemyIntent().getKind();
                battle.endTurn();
                if (intent != Intent::IntentTypeEnum::NONE) {
                    enemySprite->playAnimation(
                        intent == Intent::IntentTypeEnum::ATTACK ? "attack" : "skill",
                        Playback::ONCE_THEN_IDLE);
                }
                if (battle.getPlayer().getHealth() < previousHealth) {
                    const bool alive = battle.getPlayer().isAlive();
                    roleSprite->playAnimation(
                        alive ? "hurt" : "die",
                        alive ? Playback::ONCE_THEN_IDLE : Playback::ONCE);
                }
                refresh(battle);
            }, 2);
        if (!endTurnButton) {
            return false;
        }
        addChild(handNode, 2);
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
        endTurnButton->setEnabled(!battleOver || canReturnToMap);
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

        handNode->removeAllChildren();
        const auto& cards = battle.getHand();
        const float handWidth = getContentSize().width - 148.0f;
        const float spacing =
            std::min(96.0f, handWidth / Battle::CARDS_PER_TURN);
        const float handSpan =
            spacing * (static_cast<float>(cards.size()) - 1.0f);
        const float firstCardX = (handWidth - handSpan) / 2.0f;
        for (std::size_t index = 0; index < cards.size(); ++index) {
            const Card& card = getCard(cards[index]);
            if (auto button = CardButton::create(card)) {
                const float x =
                    firstCardX + spacing * static_cast<float>(index);
                button->setPosition(cocos2d::Vec2(x, 72.0f));
                button->setScale(spacing / 96.0f);
                button->setEnabled(!battleOver && player.canAfford(card.cost));
                button->addClickEventListener([this, &battle, index,
                                               effect =
                                                   card.effect](cocos2d::Ref*) {
                    const int previousHealth = battle.getEnemy().getHealth();
                    if (!battle.tryPlayCard(index)) {
                        return;
                    }
                    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
                    roleSprite->playAnimation(
                        effect == CardEffectEnum::DAMAGE ? "attack" : "skill",
                        Playback::ONCE_THEN_IDLE);
                    if (battle.getEnemy().getHealth() < previousHealth) {
                        const bool alive = battle.getEnemy().isAlive();
                        enemySprite->playAnimation(
                            alive ? "hurt" : "die",
                            alive ? Playback::ONCE_THEN_IDLE : Playback::ONCE);
                    }
                    refresh(battle);
                });
                handNode->addChild(button);
            }
        }
    }
};
