#pragma once

#include "ToolKits.h"

#include <functional>
#include <string>

//@brief 确定 / 取消的确认弹窗。
// 弹窗同时创建遮罩与操作按钮，调用者需要分别配置事件。把创建过程集中后，场景能复用同一结构并各自决定确认的含义。
class ConfirmDialog {
    public:
    // 一次返回三个相关节点，避免调用者依赖子节点顺序。指针默认空，使用前检查创建结果，移除遮罩后也要留意子节点寿命。
    struct Result{
        cocos2d::Node* overlay = nullptr;// 遮罩
        cocos2d::ui::Button* confirm = nullptr;
        cocos2d::ui::Button* cancel = nullptr;

    };

    static Result create(cocos2d::Node& parent, const std::string& message){
        using namespace TOOLKITS;
        auto overlay = addOverlay(parent);
        addPanel(*overlay, {960, 540}, {910, 324});
        addHeading(*overlay, "新开旅程", {960, 692}, 490, 80);
        addLabel(*overlay, message, 31, {960, 581}, TEXT_COLOR, true);
        Result result;
        result.overlay = overlay;
        result.confirm = addButton(*overlay, "确定", {800, 485}, {270, 70}, [] {});
        result.cancel = addButton(*overlay, "取消", {1120, 485}, {270, 70}, [] {},
                                  30, ButtonStyleEnum::BACK);
        return result;
    }
};
