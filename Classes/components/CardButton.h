#pragma once

#include "2d/CCActionEase.h"
#include "core/cards/Card.h"
#include "ui/CocosGUI.h"

#include <cstddef>
#include <functional>
#include <memory>

class CardButton : public cocos2d::ui::Button {
   public:
    inline static const cocos2d::Size CARD_SIZE{126.0f, 177.0f};

    /**
     * @brief 创建一个卡牌按钮实例。
     * @param card 要显示的卡牌对象。
     * @param playable 指示卡牌是否可出。
     * @param handIndex 卡牌在手牌中的索引。
     * @param onCardClicked 当卡牌被点击时的回调函数，传入手牌索引和卡牌效果。
     * @return 返回创建的 CardButton 实例，如果创建失败则返回 nullptr。
     */
    static CardButton* create(
        const Card& card,
        bool playable,
        std::size_t handIndex,
        const std::function<void(std::size_t, CardEffectEnum)>& onCardClicked) {
        std::unique_ptr<CardButton> button(new CardButton);
        if (!button->init(card.imagePath, "", "", TextureResType::LOCAL)) {
            return nullptr;
        }

        button->ignoreContentAdaptWithSize(false);
        button->setContentSize(CARD_SIZE);
        button->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        // 让不可出的牌仍能截住点击，避免误出下方被遮住的牌。
        button->setBright(playable);
        button->addClickEventListener(
            [onCardClicked, handIndex, effect = card.effect](cocos2d::Ref*) {
                onCardClicked(handIndex, effect);
            });

        button->autorelease();
        return button.release();
    }

    /**
     * @brief 检查给定的光标位置是否在卡牌按钮的范围内。
     * @param cursor 光标的屏幕坐标。
     * @return 如果光标在卡牌按钮范围内，返回 true；否则返回 false。
     */
    bool containsCursor(const cocos2d::Vec2& cursor) const {
        return cocos2d::Rect(cocos2d::Vec2::ZERO, getContentSize())
            .containsPoint(convertToNodeSpace(cursor));
    }

    /**
     * @brief
     * 设置卡牌按钮的姿态，包括位置、缩放和旋转角度，并可选择是否使用动画过渡。
     * @param position 卡牌按钮的新位置。
     * @param scale 卡牌按钮的新缩放比例。
     * @param degrees 卡牌按钮的新旋转角度（以度为单位）。
     * @param animate 是否使用动画过渡，默认为 false。
     */
    void setPose(const cocos2d::Vec2& position,
                 float scale,
                 float degrees,
                 bool animate = false) {
        constexpr int HOVER_ACTION_TAG = 1;
        constexpr float HOVER_DURATION = 0.16f;

        stopActionByTag(HOVER_ACTION_TAG);
        if (!animate) {
            setPosition(position);
            setScale(scale);
            setRotation(degrees);
            return;
        }
        auto action = cocos2d::EaseSineOut::create(cocos2d::Spawn::create(
            cocos2d::MoveTo::create(HOVER_DURATION, position),
            cocos2d::ScaleTo::create(HOVER_DURATION, scale),
            cocos2d::RotateTo::create(HOVER_DURATION, degrees), nullptr));
        action->setTag(HOVER_ACTION_TAG);
        runAction(action);
    }
};
