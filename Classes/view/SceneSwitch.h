#ifndef SLAY_THE_LIMIT_SCENE_SWITCH_H
#define SLAY_THE_LIMIT_SCENE_SWITCH_H


#include "cocos2d.h"

// 这里只需要一个构造场景的入口，static 让调用者无需先创建切换器。返回 Scene* 让引擎按统一接口管理实际节点。
// firstLaunch 是本次构造的选项，默认参数让普通返回入口沿用同一套创建逻辑。
class SceneSwitch {
public:

    static cocos2d::Scene* createScene(bool firstLaunch = false);

};

#endif
