#pragma once

#include "AnimatedRoleSprite.h"
#include "core/Battle.h"
#include "ui/CocosGUI.h"
#include "view/CardButton.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>

class BattleTopBar : public cocos2d::Node {
   public:
    /**
     * 用于创建一个 BattleTopBar 实例。
     * @param width 顶部栏的宽度。
     * @param health 生命数量。
     */
    static BattleTopBar* create(float width, int health) {
        std::unique_ptr<BattleTopBar> bar(new BattleTopBar);
        if (!bar || !bar->initialize(width, health)) {
            return nullptr;
        }
        bar->autorelease();
        return bar.release();
    }

    void setHealth(int health) { healthLabel->setString(std::to_string(health)); }

   private:
    bool initialize(float width, int health) {
        if (!Node::init()) {
            return false;
        }

        constexpr float TOP_BAR_HEIGHT = 48.0f;
        setContentSize(cocos2d::Size(width, TOP_BAR_HEIGHT));
        auto background = cocos2d::LayerColor::create(
            cocos2d::Color4B(18, 28, 42, 210), width, TOP_BAR_HEIGHT);
        if (!background) {
            return false;
        }
        addChild(background, -1);

        healthLabel = addStat("hud/heart.png", 31.0f, health);
        return healthLabel && addStat("hud/money.png", 151.0f, 0);
    }

    /**
     * 添加一个状态图标和对应的数值标签。
     * @param iconFile 图标文件路径。
     * @param x 图标和标签的水平位置。
     * @param value 初始数值。
     * @return 返回创建的数值标签。
     */
    cocos2d::Label* addStat(const char* iconFile, float x, int value) {
        const float centerY = getContentSize().height / 2.0f;
        if (auto icon = cocos2d::Sprite::create(iconFile)) {
            icon->setScale(30.0f / icon->getContentSize().width);
            icon->setPosition(x, centerY);
            addChild(icon);
        }
        auto label = cocos2d::Label::createWithSystemFont(std::to_string(value),
                                                          "Arial", 20);
        if (label) {
            label->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
            label->setPosition(x + 19.0f, centerY);
            addChild(label);
        }
        return label;
    }

    cocos2d::Label* healthLabel = nullptr;
};

class BattleView : public cocos2d::Node {
   public:
    static BattleView* create(Battle& battle, const cocos2d::Rect& visible) {
        std::unique_ptr<BattleView> view(new BattleView);
        if (!view->initialize(battle, visible)) {
            return nullptr;
        }
        view->autorelease();
        return view.release();
    }

   private:
    BattleTopBar* topBar = nullptr;
    AnimatedRoleSprite* roleSprite = nullptr;
    cocos2d::Label* statusLabel = nullptr;
    cocos2d::ui::Button* endTurnButton = nullptr;
    cocos2d::Node* handNode = nullptr;

    /**
     * @brief 初始化 BattleView。
     * @param battle 当前的战斗对象。
     * @param visible 可见区域的矩形。
     * @return 如果初始化成功，返回 true；否则返回 false。
     */
    bool initialize(Battle& battle, const cocos2d::Rect& visible) {
        if (!Node::init()) {
            return false;
        }

        setPosition(visible.origin.x, visible.origin.y);
        setContentSize(visible.size);
        const auto [width, height] = visible.size;
        const float centerY = height / 2.0f;

        // 添加背景
        auto background =
            cocos2d::Sprite::create("backgrounds/battle_background.png");
        if (!background) {
            return false;
        }
        const auto backgroundSize = background->getContentSize();
        background->setScale(std::max(width / backgroundSize.width,
                                      height / backgroundSize.height));
        background->setPosition(width / 2.0f, centerY);
        addChild(background, -1);

        const BasePlayerRole& player = battle.getPlayer();
        topBar = BattleTopBar::create(width, player.getHealth());
        roleSprite =
            AnimatedRoleSprite::create(player.getSpritePath(), player.getAnimationFile(), 1.5f);
        statusLabel = cocos2d::Label::createWithSystemFont("", "Arial", 22);
        endTurnButton = cocos2d::ui::Button::create();
        handNode = cocos2d::Node::create();
        if (!topBar || !roleSprite || !statusLabel || !endTurnButton || !handNode) {
            return false;
        }
        topBar->setPosition(0.0f, height - topBar->getContentSize().height);
        addChild(topBar, 10);

        // 管理角色
        roleSprite->setScale(0.8f);
        const float leftExtent = roleSprite->getAnchorPointInPoints().x -
                                 roleSprite->getOffsetPosition().x;
        roleSprite->setPosition(16.0f + leftExtent * roleSprite->getScaleX(),
                             centerY);
        addChild(roleSprite, 1);

        statusLabel->setPosition(width * 0.72f, centerY);
        addChild(statusLabel, 2);

        endTurnButton->setTitleFontSize(20);
        endTurnButton->setTitleText("结束回合");
        endTurnButton->setPosition(cocos2d::Vec2(width - 74.0f, 72.0f));
        endTurnButton->addClickEventListener([this, &battle](cocos2d::Ref*) {
            const int previousHealth = battle.getPlayer().getHealth();
            battle.endTurn();
            if (battle.getPlayer().getHealth() < previousHealth) {
                roleSprite->playAnimation(
                    battle.getPlayer().isAlive() ? "hurt" : "die",
                    AnimatedRoleSprite::PlaybackModeEnum::ONCE);
            }
            refresh(battle);
        });
        addChild(endTurnButton, 2);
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
        endTurnButton->setEnabled(!battleOver);

        std::string status =
            "算力 " + std::to_string(player.getEnergy()) + "    格挡 " +
            std::to_string(player.getBlock()) + "\n" + enemy.getName() + "  " +
            std::to_string(enemy.getHealth()) + "/" + std::to_string(enemy.getMaxHealth());
        if (battleOver) {
            status += player.isAlive() ? "\n战斗胜利" : "\n战斗失败";
        } else {
            status += "\n敌方攻击 " + std::to_string(Battle::ENEMY_ATTACK_DAMAGE);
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
                const float x = firstCardX + spacing * static_cast<float>(index);
                button->setPosition(cocos2d::Vec2(x, 72.0f));
                button->setScale(spacing / 96.0f);
                button->setEnabled(!battleOver && player.canAfford(card.cost));
                button->addClickEventListener(
                    [this, &battle, index, effect = card.effect](cocos2d::Ref*) {
                        if (battle.tryPlayCard(index)) {
                            if (effect == CardEffectEnum::DAMAGE) {
                                this->roleSprite->playAnimation(
                                    "attack", AnimatedRoleSprite::PlaybackModeEnum::ONCE);
                            } else {
                                this->roleSprite->playAnimation(
                                    "skill", AnimatedRoleSprite::PlaybackModeEnum::ONCE);
                            }

                            refresh(battle);
                        }
                    });
                handNode->addChild(button);
            }
        }
    }
};
