#pragma once

#include "2d/CCNode.h"
#include "CardButton.h"
#include "core/battle/Battle.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>

// 显示战斗手牌，并将卡牌点击交给战斗界面处理。
class BattleHand : public cocos2d::Node {
   public:
    static BattleHand* create(const cocos2d::Size& size) {
        std::unique_ptr<BattleHand> hand(new BattleHand);
        if (!hand->init()) {
            return nullptr;
        }
        hand->setContentSize(size);
        hand->autorelease();
        return hand.release();
    }

    // 刷新手牌，并在点击时传出手牌索引和卡牌效果。
    void refresh(
        const Battle& battle,
        const std::function<void(std::size_t, CardEffectEnum)>& onCardClicked) {
        removeAllChildren();
        const auto& cards = battle.getHand();
        if (cards.empty()) {
            return;
        }

        constexpr float RADIUS = 500.0f;
        constexpr float MAX_ADJACENT_ANGLE = 12.0f;  // 相邻两张牌的角度差上限。
        constexpr float CARD_HALF_DIAGONAL = 109.0f;
        const float screenWidth = getContentSize().width;
        const float middle = (static_cast<float>(cards.size()) - 1.0f) / 2.0f;

        // 按满手牌预留空间，避免出牌后剩余牌变大或上下跳动。
        const float layoutMiddle =
            std::max(middle, (Battle::CARDS_PER_TURN - 1) / 2.0f);
        const float edgeAngle =
            CC_DEGREES_TO_RADIANS(layoutMiddle * MAX_ADJACENT_ANGLE);
        const float availableWidth = std::max(1.0f, screenWidth - 240.0f);
        const float handWidth =
            2.0f * (RADIUS * std::sin(edgeAngle) + CARD_HALF_DIAGONAL);
        const float scale = std::min(1.0f, availableWidth / handWidth);
        // 最外侧的牌中心离底边至少半个牌对角线。
        const cocos2d::Vec2 circleCenter(
            screenWidth / 2.0f,
            (CARD_HALF_DIAGONAL - RADIUS * std::cos(edgeAngle)) * scale);

        const auto& player = battle.getPlayer();
        const bool battleOver = battle.isOver();
        for (std::size_t handIndex = 0; handIndex < cards.size(); ++handIndex) {
            const Card& card = getCard(cards[handIndex]);
            const bool playable = !battleOver && player.canAfford(card.cost);
            if (auto button = CardButton::create(card, playable)) {
                const float degrees = (static_cast<float>(handIndex) - middle) *
                                      MAX_ADJACENT_ANGLE;
                const float radians = CC_DEGREES_TO_RADIANS(degrees);
                const cocos2d::Vec2 direction(std::sin(radians),
                                              std::cos(radians));
                button->setPosition(circleCenter +
                                    direction * (RADIUS * scale));
                button->setScale(scale);
                button->setRotation(degrees);
                button->addClickEventListener(
                    [onCardClicked, handIndex, effect = card.effect](
                        cocos2d::Ref*) { onCardClicked(handIndex, effect); });
                addChild(button);
            }
        }
    }
};
