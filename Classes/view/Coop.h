#pragma once

namespace cocos2d { class Scene; }

void startCoop();
bool isCoopInput();
void startLanLobby();
void openLanLobby(cocos2d::Scene& scene);
void suspendLanLobby();
