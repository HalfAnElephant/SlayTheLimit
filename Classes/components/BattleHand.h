#pragma once

#include "2d/CCNode.h"
#include "CardButton.h"
#include "HoverListener.h"
#include "core/battle/Battle.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

// 显示战斗手牌，并将卡牌点击交给战斗界面处理。
// 一手牌共用局部坐标和显示层级，继承 Node 便于整体移动。手牌区域组合多个按钮，具体某张牌的点击仍由对应控件处理。
// 手牌顺序会随出牌和抽牌变化。回调里的下标只对对应的一次布局有效，不能当成永久卡牌编号。
class BattleHand : public cocos2d::Node {
   private:
    // 横向间距随手牌数收窄，弧高单独限制，保证两端的牌不被窗口裁切。
    static constexpr float HOVER_LIFT = 76.0f;
    static constexpr float HOVER_SCALE = 1.60f;
    static constexpr float CENTER_Y = 176.0f;

   public:
    static BattleHand* create(const cocos2d::Size& size) {
        std::unique_ptr<BattleHand> hand(new BattleHand);
        if (!hand->init()) {
            return nullptr;
        }
        hand->setContentSize(size);
        hand->hoverListener.attach(*hand, [owner = hand.get()](auto cursor) {
            if (cursor) {
                owner->updateHover(*cursor);
            } else if (owner->interactionEnabled) {
                owner->setHoveredCard(nullptr, true);
            }
        });
        hand->autorelease();
        return hand.release();
    }

    cocos2d::Vec2 cardPosition(int index) const {
        if (index<0 || static_cast<std::size_t>(index)>=handCards.size())
            return {getContentSize().width/2,CENTER_Y};
        return handCards[index].button->getPosition();
    }

    // 用原手牌飞向目标区域，保持鼠标悬停时的起始位置和牌面。
    void playTo(std::size_t index, cocos2d::Vec2 destination) {
        if (index>=handCards.size()) return;
        auto button=handCards[index].button;
        button->stopAllActions();
        button->setFocused(false);
        button->setLocalZOrder(static_cast<int>(handCards.size())+2);
        button->runAction(cocos2d::Spawn::create(
            cocos2d::EaseSineIn::create(cocos2d::MoveTo::create(.42f,destination)),
            cocos2d::ScaleTo::create(.42f,.12f),
            cocos2d::FadeOut::create(.42f),nullptr));
    }

    void setInputEnabled(bool enabled) {
        interactionEnabled = enabled;
        for (auto& card : handCards) card.button->setTouchEnabled(enabled);
        if (!enabled) setHoveredCard(nullptr, true);
    }

    // 刷新手牌，并在点击时传出手牌索引和卡牌类型。
    // 传类型而不是效果：一张牌可以有多个效果，类型只有一个，
    // 而且 UI 想知道的本来就是「这是攻击牌还是技能牌」。
    void refresh(
        const Battle& battle,
        const std::function<void(std::size_t, CardTypeEnum)>& onCardClicked,
        bool enabled = true, int selectedIndex = -1, int target = 0) {
        interactionEnabled = enabled;
        hoveredCard = nullptr;
        handCards.clear();
        removeAllChildren();
        CardButton* selectedCard = nullptr;
        const auto& cards = battle.getHand();
        if (cards.empty()) {
            return;
        }

        const float middle = (static_cast<float>(cards.size()) - 1.0f) / 2.0f;
        const float halfCount = std::max(middle, (Battle::CARDS_PER_TURN - 1) / 2.0f);
        const float gap = std::min(176.f, (getContentSize().width - 918.f) / (2*halfCount));
        const float angleStep = 10.f / halfCount;
        for (std::size_t handIndex = 0; handIndex < cards.size(); ++handIndex) {
            const Card& card = getCard(cards[handIndex]);
            const bool playable = (enabled || static_cast<int>(handIndex)==selectedIndex) && battle.canPlayCard(handIndex);
            auto* button =
                CardButton::create(card, playable, handIndex, onCardClicked,
                                   battle.getCardCost(handIndex), battle.describeHandCard(handIndex, target));
            if (!button) {
                continue;
            }
            button->setTouchEnabled(enabled);
            if (static_cast<int>(handIndex) == selectedIndex) {
                button->setOpacity(255);
                selectedCard = button;
            }
            addChild(button, static_cast<int>(handCards.size()));
            handCards.push_back(
                {button, (static_cast<float>(handIndex) - middle) * angleStep,
                getContentSize().width*.5f + (static_cast<float>(handIndex) - middle) * gap});
        }
        setHoveredCard(selectedCard, false);
        if (auto cursor = hoverListener.getCursor(); enabled && cursor) {
            updateHover(*cursor);
        }
    }

   private:
    // 把同一个手牌位置的显示状态集中起来。相同卡牌编号可能出现多次，每个位置仍需独立响应悬停和选择。
    class HandCard {
       public:
        CardButton* button;
        float restAngle;
        float restX;
    };

    std::vector<HandCard> handCards;
    CardButton* hoveredCard = nullptr;
    bool interactionEnabled = true;
    HoverListener hoverListener;

    void onExit() override {
        setHoveredCard(nullptr, false);
        Node::onExit();
    }

    void updateHover(const cocos2d::Vec2& position) {
        if (!interactionEnabled) return;
        // 优先命中当前置顶的牌，其余牌按绘制顺序从上往下检查。
        if (hoveredCard && hoveredCard->containsCursor(position)) {
            return;
        }
        const auto hit = std::find_if(
            handCards.rbegin(), handCards.rend(), [&](const HandCard& card) {
                return card.button->containsCursor(position);
            });
        setHoveredCard(hit == handCards.rend() ? nullptr : hit->button, true);
    }

    /**
     * @brief 设置当前悬浮的卡牌按钮，并调整其他卡牌的悬浮姿态。
     */
    void setHoveredCard(CardButton* hovered, bool animate) {
        if (hovered == hoveredCard && animate) {
            return;
        }
        hoveredCard = hovered;
        float sideOffset = hovered ? -35.f : 0.f;
        for (std::size_t index = 0; index < handCards.size(); ++index) {
            const auto& [button, angle, x] = handCards[index];
            const bool isHovered = button == hovered;
            cocos2d::Vec2 position(x + sideOffset, CENTER_Y - .17f * angle * angle);
            float scale = 1.0f;
            if (isHovered) {
                position = {x, CENTER_Y + HOVER_LIFT};
                scale = HOVER_SCALE;
                sideOffset = 35.f;
            }
            const auto zOrder = isHovered ? handCards.size() + 1 : index;
            button->setFocused(isHovered);
            button->setLocalZOrder(static_cast<int>(zOrder));
            button->setPose(position, scale, isHovered ? 0.0f : angle, animate);
        }
    }
};
