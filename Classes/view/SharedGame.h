#pragma once
// 主机提供画面并处理输入，客机显示收到的画面。房间和节点按可写引用传入，更新一次就作用在现有连接和场景上。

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
