#pragma once
// 把挑战入口与具体场景类分开，其他模块无需知道挑战内部的阶段枚举，也无需依赖它的控件布局。

#include "cocos2d.h"

cocos2d::Scene* createMirrorChallenge();
