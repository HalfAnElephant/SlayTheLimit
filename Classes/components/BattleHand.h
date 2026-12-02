#pragma once

#include "2d/CCNode.h"
#include "CardButton.h"
#include "base/CCEventDispatcher.h"
#include "base/CCEventListenerMouse.h"
#include "base/CCEventMouse.h"
#include "core/battle/Battle.h"

#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
#include "base/CCDirector.h"
#include "platform/desktop/CCGLViewImpl-desktop.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

// 显示战斗手牌，并将卡牌点击交给战斗界面处理。
class BattleHand : public cocos2d::Node {
   private:
    // 扇形布局。长度用游戏坐标单位，角度用度。
    static constexpr float FAN_RADIUS = 1000.0f;  // 圆心到牌中心的距离。
    static constexpr float MAX_ADJACENT_ANGLE =
        6.0f;  // 静止时相邻牌的角度差上限。
    static constexpr float MAX_FAN_HALF_ANGLE =
        60.0f;  // 静止时单侧扇形角度上限。
    // 扇形最高点距底边为牌对角线的 1/2。
    static constexpr float FAN_TOP_HEIGHT_DIVISOR = 2.0f;

    // 悬浮时的牌位变化。
    static constexpr float HOVER_NEIGHBOR_ANGLE =
        1.0f;  // 两侧牌向外转动的角度（度）。
    static constexpr float HOVER_LIFT =
        32.0f;  // 悬浮牌向上移动的距离（游戏坐标单位）。
    static constexpr float HOVER_SCALE = 1.38f;  // 悬浮牌的尺寸倍数。

   public:
    static BattleHand* create(const cocos2d::Size& size) {
        std::unique_ptr<BattleHand> hand(new BattleHand);
        if (!hand->init()) {
            return nullptr;
        }
        hand->setContentSize(size);
        hand->listenForHover();
        hand->autorelease();
        return hand.release();
    }

    // 刷新手牌，并在点击时传出手牌索引和卡牌效果。
    void refresh(
        const Battle& battle,
        const std::function<void(std::size_t, CardEffectEnum)>& onCardClicked) {
        hoveredCard = nullptr;
        handCards.clear();
        removeAllChildren();
        const auto& cards = battle.getHand();
        if (cards.empty()) {
            return;
        }

        const auto& [cardWidth, cardHeight] = CardButton::CARD_SIZE;
        const float cardDiagonal = std::hypot(cardWidth, cardHeight);
        const float screenWidth = getContentSize().width;
        circleCenter.set(screenWidth / 2.0f,
                         cardDiagonal / FAN_TOP_HEIGHT_DIVISOR - FAN_RADIUS);

        const float middle = (static_cast<float>(cards.size()) - 1.0f) / 2.0f;
        // 至少按一轮的抽牌数计算角度间隔，避免出牌后剩余牌突然散开。
        const float layoutMiddle =
            std::max(middle, (Battle::CARDS_PER_TURN - 1) / 2.0f);
        // 扣除两端的牌角空间，由剩余宽度反推最外侧牌的角度。
        const float edgeSine = std::clamp(
            (screenWidth - cardDiagonal) / (2.0f * FAN_RADIUS), 0.0f, 1.0f);
        const float widthAngle = CC_RADIANS_TO_DEGREES(std::asin(edgeSine));
        const float angleStep =
            std::min({MAX_ADJACENT_ANGLE, MAX_FAN_HALF_ANGLE / layoutMiddle,
                      widthAngle / layoutMiddle});

        const auto& player = battle.getPlayer();
        const bool battleOver = battle.isOver();
        for (std::size_t handIndex = 0; handIndex < cards.size(); ++handIndex) {
            const Card& card = getCard(cards[handIndex]);
            const bool playable = !battleOver && player.canAfford(card.cost);
            auto* button =
                CardButton::create(card, playable, handIndex, onCardClicked);
            if (!button) {
                continue;
            }
            addChild(button, static_cast<int>(handCards.size()));
            handCards.push_back(
                {button, (static_cast<float>(handIndex) - middle) * angleStep});
        }
        setHoveredCard(nullptr, false);
        if (cursor) {
            updateHover(*cursor);
        }
    }

   private:
    class HandCard {
       public:
        CardButton* button;
        float restAngle;
    };

    std::vector<HandCard> handCards;
    cocos2d::Vec2 circleCenter;
    CardButton* hoveredCard = nullptr;
    std::optional<cocos2d::Vec2> cursor;

    static cocos2d::Vec2 getFanDirection(float degrees) {
        const float radians = CC_DEGREES_TO_RADIANS(degrees);
        // 以正上方为零度，顺时针为正。
        return {std::sin(radians), std::cos(radians)};
    }

    /**
     * @brief 监听鼠标悬停事件，并在鼠标移动时更新手牌的悬浮状态。
     * 该方法会在 BattleHand
     * 节点被创建后调用，以确保手牌能够正确响应鼠标悬停事件。
     */
    void listenForHover() {
        auto mouse = cocos2d::EventListenerMouse::create();
        const auto updateCursor = [this](cocos2d::EventMouse* event) {
            // 桌面事件的光标坐标已经转换为游戏坐标。
            cursor = cocos2d::Vec2(event->getCursorX(), event->getCursorY());
            updateHover(*cursor);
        };
        mouse->onMouseUp = updateCursor;
        mouse->onMouseMove = [updateCursor](cocos2d::EventMouse* event) {
            using MouseButton = cocos2d::EventMouse::MouseButton;
            if (event->getMouseButton() == MouseButton::BUTTON_UNSET) {
                updateCursor(event);
            }
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse,
                                                                     this);
#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
        scheduleUpdate();
#endif
    }

#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
    void update(float) override {
        if (!cursor) {
            return;
        }
        // Cocos 的鼠标移动事件不会通知手牌鼠标已离开窗口。
        auto view = static_cast<cocos2d::GLViewImpl*>(
            cocos2d::Director::getInstance()->getOpenGLView());
        auto window = view->getWindow();
        if (!glfwGetWindowAttrib(window, GLFW_HOVERED) ||
            !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            cursor.reset();
            setHoveredCard(nullptr, true);
        }
    }
#endif

    void onExit() override {
        cursor.reset();
        setHoveredCard(nullptr, false);
        Node::onExit();
    }

    void updateHover(const cocos2d::Vec2& position) {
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
        float sideOffset = hovered ? -HOVER_NEIGHBOR_ANGLE : 0.0f;
        for (std::size_t index = 0; index < handCards.size(); ++index) {
            const auto& [button, restAngle] = handCards[index];
            const bool isHovered = button == hovered;
            const float angle = isHovered ? restAngle : restAngle + sideOffset;
            const auto direction = getFanDirection(angle);
            auto position = circleCenter + direction * FAN_RADIUS;
            float scale = 1.0f;
            if (isHovered) {
                position.y += HOVER_LIFT;
                scale = HOVER_SCALE;
                sideOffset = HOVER_NEIGHBOR_ANGLE;
            }
            // const auto zOrder = isHovered ? handCards.size() : index;
            const auto zOrder = index;
            button->setLocalZOrder(static_cast<int>(zOrder));
            button->setPose(position, scale, angle, animate);
        }
    }
};
