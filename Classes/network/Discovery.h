#pragma once

#include "network/LanRoom.h"

#include <vector>

namespace lan {
// 浏览、发布和停止共用一个模式参数，调用时必须明确选择当前操作。
enum class DiscoveryEnum { STOP, BROWSE, PUBLISH };

// 同时返回房间列表与失败标记，区分附近无人开房和发现服务不可用。按值交给界面，平台下一次回调不会直接改写这一份列表。
struct Directory {
    std::vector<RoomInfo> rooms;
    bool failed = false;
};

void setDiscovery(DiscoveryEnum mode, const RoomInfo& room = {});
Directory getDirectory();

// 系统可能在停止搜索以后才返回解析结果，代次不同的回调必须丢弃。
void changeService(DiscoveryEnum mode, int generation, const std::string& name, int port);
void serviceChanged(int generation, const std::string& name, const std::string& address, int port);
void serviceFailed(int generation);
}  // namespace lan
