#pragma once

#include "components/ToolKits.h"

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
