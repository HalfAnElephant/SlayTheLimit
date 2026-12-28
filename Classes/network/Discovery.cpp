#include "network/Discovery.h"
// 互斥锁保护共享目录，轮次号过滤上一轮迟到的回调。即使回调按顺序拿到锁，旧请求也可能比新请求更晚完成，所以两种检查各有作用。

#include <algorithm>
#include <mutex>

namespace lan {
namespace {
std::mutex guard;
Directory directory;
int generation = 0;
}

void setDiscovery(DiscoveryEnum mode, const RoomInfo& room) {
    int current;
    {
        std::lock_guard lock(guard);
        current = ++generation;
        directory = {};
    }
    changeService(mode, current, "SLT2-" + std::to_string(room.id), room.port);
}

Directory getDirectory() {
    std::lock_guard lock(guard);
    return directory;
}

void serviceFailed(int current) {
    std::lock_guard lock(guard);
    if (generation == current) directory.failed = true;
}

void serviceChanged(int current, const std::string& name, const std::string& address, int port) {
    if (!name.starts_with("SLT2-") || name.size() != 11 || name.find_first_not_of("0123456789", 5) != std::string::npos)
        return;
    RoomInfo room{static_cast<unsigned>(std::stoi(name.substr(5))), address, port};
    if (port && !isValidRoom(room)) return;
    std::lock_guard lock(guard);
    if (generation != current) return;
    auto& rooms = directory.rooms;
    auto it = std::lower_bound(rooms.begin(), rooms.end(), room.id,
        [](const RoomInfo& item, unsigned id) { return item.id < id; });
    if (it != rooms.end() && it->id == room.id) {
        if (port) *it = room;
        else rooms.erase(it);
    } else if (port && rooms.size() < 64) {
        rooms.insert(it, room);
    }
}

#if !defined(TEST_DISCOVERY) && !defined(__APPLE__) && !defined(__ANDROID__) && !defined(_WIN32)
void changeService(DiscoveryEnum mode, int current, const std::string&, int) {
    if (mode != DiscoveryEnum::STOP) serviceFailed(current);
}
#endif
}  // namespace lan
