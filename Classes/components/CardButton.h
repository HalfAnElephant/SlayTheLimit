#pragma once

#include "ToolKits.h"
#include "core/cards/Card.h"
#include "ui/CocosGUI.h"

#include <memory>
#include <string>

using namespace TOOLKITS;
/**
 * @brief CardButton 类，继承自 cocos2d::ui::Button，用于显示卡牌信息。
 * 该类提供了一个静态创建方法 create()，用于创建 CardButton
 * 实例，并在按钮上显示卡牌的名称和费用。
 * @note 该类使用了 std::unique_ptr
 * 来管理内存，确保在创建失败时不会发生内存泄漏。
 */
class CardButton : public cocos2d::ui::Button {
   public:
    static CardButton* create(const Card& card) {
        std::unique_ptr<CardButton> button(new CardButton);
        if (!button->init(card.imagePath, "", "", TextureResType::LOCAL)) {
            return nullptr;
        }

        button->ignoreContentAdaptWithSize(false);
        button->setContentSize(cocos2d::Size(126.0f, 177.0f));
        button->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        auto caption =
            addLabel(*button, std::to_string(card.cost) + "  " + card.name, 14,
                     cocos2d::Vec2(42.0f, -8.0f), TEXT_COLOR, false);
        if (!caption) {
            return nullptr;
        }

        button->autorelease();
        return button.release();
    }
};
