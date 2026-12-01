#pragma once

#include "cocos2d.h"
#include "game/RunState.h"

/** @brief 展示本局进度并处理地图节点入口、战后选牌和重新开局。 */
class RunScene : public cocos2d::Scene {
   public:
    static cocos2d::Scene* createScene(RunState runState);

   private:
    explicit RunScene(RunState runState);
    bool init() override;

    RunState runState;
};
