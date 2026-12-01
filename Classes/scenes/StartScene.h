#pragma once

#include "cocos2d.h"

/** @brief 展示角色预览，并在玩家确认出战后创建新一局。 */
class StartScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();

    bool init() override;

    CREATE_FUNC(StartScene);
};
