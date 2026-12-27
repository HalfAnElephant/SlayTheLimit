#pragma once

namespace cocos2d { class Scene; }

cocos2d::Scene* createDuoScene(bool training);
void startCoop();
bool isCoopInput();
void startLanLobby();
void openLanLobby(cocos2d::Scene& scene);
void suspendLanLobby();
