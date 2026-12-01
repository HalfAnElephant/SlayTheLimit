#pragma once

#include "core/Card.h"
#include "ui/CocosGUI.h"

#include <memory>
#include <string>

class CardButton : public cocos2d::ui::Button {
   public:
    static CardButton* create(const Card& card) {
        std::unique_ptr<CardButton> button(new CardButton);
        if (!button->init(card.imagePath, "", "", TextureResType::LOCAL)) {
            return nullptr;
        }

        button->ignoreContentAdaptWithSize(false);
        button->setContentSize(cocos2d::Size(126.0f, 177.0f));
        auto caption = cocos2d::Label::createWithSystemFont(
            std::to_string(card.cost) + "  " + card.name, "Arial", 14);
        if (!caption) {
            return nullptr;
        }
        caption->setPosition(42.0f, -8.0f);
        button->addChild(caption);
        button->autorelease();
        return button.release();
    }
};
