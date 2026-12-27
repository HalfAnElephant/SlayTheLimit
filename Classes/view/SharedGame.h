#pragma once

namespace cocos2d { class Scene; class Node; }

namespace lan {
class LanRoom;
void watchLocalInput();
void resetStream();
void updateHost(LanRoom& room, cocos2d::Scene& scene, bool playable);
void showGuestScreen(LanRoom& room, cocos2d::Node& layer);
void updateGuest(LanRoom& room, cocos2d::Node& layer);
bool isPartnerInput();
}  // namespace lan
