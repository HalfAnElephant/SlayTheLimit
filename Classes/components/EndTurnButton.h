#pragma once

#include "ui/UIButton.h"

#include <functional>
#include <memory>

// 战斗右下角的操作按钮，点击后将操作交给战斗界面。
class EndTurnButton : public cocos2d::ui::Button {
   public:
    static EndTurnButton* create(const std::function<void()>& onClick) {
        std::unique_ptr<EndTurnButton> button(new EndTurnButton);
        if (!button->init()) {
            return nullptr;
        }
        button->setTitleText("结束回合");
        button->setTitleFontSize(30);
        button->addClickEventListener([onClick](cocos2d::Ref*) { onClick(); });
        button->autorelease();
        return button.release();
    }

    void showBattleResult(bool won) {
        setTitleText(won ? "战斗奖励" : "继续");
    }
};
