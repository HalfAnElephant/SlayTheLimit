#pragma once

#include "network/LanRoom.h"

#include <vector>

namespace lan {
enum class DiscoveryEnum { STOP, BROWSE, PUBLISH };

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
