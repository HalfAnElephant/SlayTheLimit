#pragma once

#include "components/ToolKits.h"

// 结束回合是一项按钮操作，复用 ui::Button 的事件分发与可用状态。按钮只表达请求，回合推进与敌人行动由 Battle 管理。
// 这样播放动画时能单独限制交互，无需把控件状态写进战斗存档。
class EndTurnButton : public cocos2d::ui::Button {
   public:
    static EndTurnButton* create(const std::function<void()>& onClick) {
        std::unique_ptr<EndTurnButton> button(new EndTurnButton);
        if (!button->init()) return nullptr;
        button->loadTextureNormal("ui/end-turn.png");
        button->ignoreContentAdaptWithSize(false);
        button->setContentSize({262,105});
        button->setTitleText("结束回合");
        button->setTitleFontSize(30);
        button->setTitleColor({65,34,19});
        button->getTitleRenderer()->enableShadow({255,239,170,240},{0,-1});
        button->setPressedActionEnabled(true);
        button->addClickEventListener([onClick](cocos2d::Ref*) { onClick(); });
        button->autorelease();
        return button.release();
    }
    void showBattleResult(bool won) {setTitleText(won?"领取奖励":"旅程结算");}
};
