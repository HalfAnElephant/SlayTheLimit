#ifndef SLAY_THE_LIMIT_BATTLE_SCENE_H
#define SLAY_THE_LIMIT_BATTLE_SCENE_H

#include "cocos2d.h"
#include "core/Battle.h"

class BattleScene : public cocos2d::Scene {
   public:
    static cocos2d::Scene* createScene();

    bool init() override;

    // 点击关闭菜单项时调用的回调函数。
    void menuCloseCallback(cocos2d::Ref* sender);

    // 此宏生成静态 create() 方法，用于创建并初始化场景。
    CREATE_FUNC(BattleScene);

   private:
    Battle battle;
};

#endif  // SLAY_THE_LIMIT_BATTLE_SCENE_H
