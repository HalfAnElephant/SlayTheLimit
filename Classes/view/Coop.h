#pragma once
// 启动大厅、暂停大厅和判断输入来源是跨场景入口。只需要 Scene 的引用时可前置声明，避免包含整个场景实现。

#include <string>
namespace lan { class LanRoom; }
namespace cocos2d { class Scene; }

cocos2d::Scene* createDuoScene(lan::LanRoom& room, bool training);
void publishDuo(cocos2d::Scene& scene, bool reconnect, bool acceptInput);
bool receiveDuo(cocos2d::Scene& scene, unsigned version, const std::string& data);
void startCoop();
bool isCoopInput();
void startLanLobby();
void openLanLobby(cocos2d::Scene& scene);
void suspendLanLobby();
