#pragma once

#include "ToolKits.h"

#include <functional>
#include <string>

//@brief 确定 / 取消的确认弹窗。
class ConfirmDialog {
    public:
    struct Result{
        cocos2d::Node* overlay = nullptr;// 遮罩
        cocos2d::ui::Button* confirm = nullptr;
        cocos2d::ui::Button* cancel = nullptr;

    };

    static Result create(cocos2d::Node& parent, const std::string& message){
        using namespace TOOLKITS;
        // 用可见区域尺寸，而不是固定常量：标题界面没有缩放画布
        const auto visible = cocos2d::Director::getInstance()->getVisibleSize();
        const float width = visible.width;
        const float height = visible.height;

        //画遮罩，防止点击的穿透
        auto overlay = cocos2d::ui::Layout::create();
        overlay->setContentSize({width, height});
        overlay->setTouchEnabled(true);
        parent.addChild(overlay, 100);
        overlay->addChild(cocos2d::LayerColor::create(cocos2d::Color4B(0, 0, 0, 160), width, height));
        //画面板
        auto panel = cocos2d::DrawNode::create();
        drawPanel(*panel, {width / 2 - 260, height / 2 - 90}, {width / 2 + 260, height / 2 + 90}, PANEL, LINE);
        overlay->addChild(panel);

        addLabel(*overlay, message, 20, {width / 2, height / 2 + 35},TEXT_COLOR, true);

        Result result;
        result.overlay = overlay;
        result.confirm = addButton(*overlay, "确定",{width / 2 - 95, height / 2 - 40},{170, 44}, [] {});
        result.cancel = addButton(*overlay, "取消",{width / 2 + 95, height / 2 - 40},{170, 44}, [] {});
        return result;
    }
};
