#pragma once
// 启动大厅、暂停大厅和判断输入来源是跨场景入口。只需要 Scene 的引用时可前置声明，避免包含整个场景实现。

namespace cocos2d { class Scene; }

cocos2d::Scene* createDuoScene(bool training);
void startCoop();
bool isCoopInput();
void startLanLobby();
void openLanLobby(cocos2d::Scene& scene);
void suspendLanLobby();
