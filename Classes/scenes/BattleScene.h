#pragma once

#include "cocos2d.h"
#include "game/Battle.h"

/** @brief 展示战斗状态并将选牌、确认目标和结束回合等操作交给战斗规则处理。 */
class BattleScene : public cocos2d::Scene {
   public:
    static cocos2d::Scene* createScene(const RunState& run);

   private:
    explicit BattleScene(const RunState& run);
    bool init() override;
    void redraw();
    void finish();

    RunState run;
    Battle battle;
    cocos2d::Node* view = nullptr;
    int selected = -1;
};
