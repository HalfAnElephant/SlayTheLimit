#pragma once

#include "2d/CCLayer.h"
#include "core/cards/Card.h"
#include "ui/CocosGUI.h"

#include <memory>

class CardButton : public cocos2d::ui::Button {
   public:
    static CardButton* create(const Card& card, bool playable) {
        std::unique_ptr<CardButton> button(new CardButton);
        if (!button->init(card.imagePath, "", "", TextureResType::LOCAL)) {
            return nullptr;
        }

        button->ignoreContentAdaptWithSize(false);
        button->setContentSize(cocos2d::Size(126.0f, 177.0f));
        button->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        // shortcut:
        // 按当前牌面模板遮住印在图片里的名称，更换模板时更新覆盖区域。
        const auto titleColor = playable ? cocos2d::Color4B(21, 46, 64, 255)
                                         : cocos2d::Color4B(42, 42, 42, 255);
        auto titleCover = cocos2d::LayerColor::create(titleColor, 92.0f, 14.0f);
        if (!titleCover) {
            return nullptr;
        }
        titleCover->setPosition(23.0f, 155.0f);
        button->addChild(titleCover);
        // 让不可出的牌仍能截住点击，避免误出下方被遮住的牌。
        button->setBright(playable);

        button->autorelease();
        return button.release();
    }
};
