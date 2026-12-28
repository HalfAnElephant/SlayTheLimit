#include "network/Discovery.h"
// 通过模拟发现回调和本机连接检查房间状态。可验证旧轮次过滤与消息处理，跨设备组网仍取决于真实平台的发现服务和网络权限。
#include "network/LanRoom.h"

#include <cassert>
#include <chrono>
#include <thread>

using namespace lan;
using namespace std::chrono_literals;

namespace {
using Phase = PhaseEnum;
int generation = 0;

void checkDirectory() {
    assert(isLocalAddress("100.64.0.1") && isLocalAddress("100.127.255.254"));
    assert(!isLocalAddress("100.63.255.254") && !isLocalAddress("100.128.0.1"));
    setDiscovery(DiscoveryEnum::BROWSE);
    serviceChanged(generation, "SLT2-123456", "192.168.1.4", 55432);
    serviceChanged(generation, "SLT2-123456", "192.168.1.7", 55432);
    serviceChanged(generation, "SLT2-456789", "172.16.1.5", 53400);
    serviceChanged(generation, "SLT2-999999", "203.0.113.2", 53400);
    serviceChanged(generation, "SLT2-999999", "172.32.0.2", 53400);
    serviceChanged(generation, "SLT2-999999", "192.168.0.2", 65536);
    serviceChanged(generation, "SLT2-bad-id", "192.168.0.2", 53400);
    serviceChanged(generation, "SLT1-123456", "192.168.0.2", 53400);
    auto rooms = getDirectory().rooms;
    assert(rooms.size() == 2 && rooms.front().address == "192.168.1.7");
    serviceChanged(generation, "SLT2-123456", "", 0);
    assert(getDirectory().rooms.size() == 1);
    int before = generation;
    setDiscovery(DiscoveryEnum::STOP);
    serviceFailed(before);
    serviceChanged(before, "SLT2-123456", "192.168.1.4", 55432);
    assert(getDirectory().rooms.empty() && !getDirectory().failed);
}

void until(LanRoom& host, LanRoom& guest, auto ready) {
    auto end = LanRoom::Clock::now() + 4s;
    while (!ready()) {
        assert(LanRoom::Clock::now() < end);
        host.poll();
        guest.poll();
        std::this_thread::sleep_for(1ms);
    }
}

void checkRoom() {
    LanRoom host, guest, extra;
    assert(!guest.join({100001, "203.0.113.1", 50000}));
    assert(host.create());
    RoomInfo target = host.getRoom();
    target.address = "127.0.0.1";
    auto request = [&] {
        assert(guest.join(target));
        until(host, guest, [&] { return host.getPhase() == Phase::PENDING && guest.getPhase() == Phase::PENDING; });
        assert(!host.canSendState());
        assert(host.getPairNumber() >= 1000 && host.getPairNumber() == guest.getPairNumber());
    };
    request();
    host.decide(false);
    until(host, guest, [&] { return guest.getPhase() == Phase::IDLE; });
    assert(host.getPhase() == Phase::OPEN && !guest.getMessage().empty());

    request();
    guest.leave();
    until(host, guest, [&] { return host.getPhase() == Phase::OPEN; });
    assert(!host.getPairNumber());
    request();
    host.poll(LanRoom::Clock::now() + 31s);
    until(host, guest, [&] { return guest.getPhase() == Phase::IDLE; });
    assert(host.getPhase() == Phase::OPEN && !host.getPairNumber());

    request();
    host.decide(true);
    auto playing = [&] { return guest.getPhase() == Phase::PLAYING && host.canSendState(); };
    until(host, guest, playing);
    assert(extra.join(target));
    until(host, extra, [&] { return extra.getPhase() == Phase::IDLE; });
    assert(playing());

    unsigned revision = 1;
    std::string data;
    host.sendState(3, {});
    host.sendState(0, "invalid");
    assert(host.canSendState());
    host.sendState(0, {});
    until(host, guest, [&] { return guest.takeState(revision, data); });
    assert(revision == 0 && data.empty());
    until(host, guest, playing);
    std::string state(LanRoom::MAX_STATE, '\0');
    state.back() = 'x';
    host.sendState(7, state);
    assert(!host.canSendState());
    until(host, guest, [&] { return guest.takeState(revision, data); });
    assert(revision == 7 && data == state);
    until(host, guest, playing);
    host.sendState(7, "held");
    until(host, guest, playing);
    host.sendState(8, "fresh");
    until(host, guest, playing);
    assert(guest.takeState(revision, data));
    assert(revision == 8 && data == "fresh");
    guest.sendCommand({8, 0x81000000u});
    guest.sendCommand({8, 0x01010000u});
    guest.sendCommand({8, 0x01020000u});
    host.sendState(9, "next");
    until(host, guest, [&] { return guest.takeState(revision, data); });
    until(host, guest, playing);
    GameCommand waiting{};
    assert(host.takeCommand(waiting) && waiting.value == 0x01010000u && waiting.revision == 8);
    assert(!host.takeCommand(waiting));

    // 主线程短暂停顿后先读取已到达的确认。
    host.sendState(10, "resume");
    until(host, guest, [&] { return guest.takeState(revision, data); });
    std::this_thread::sleep_for(50ms);
    host.poll(LanRoom::Clock::now() + 13s);
    assert(playing());
    guest.suspend();
    until(host, guest, [&] { return host.getPhase() == Phase::RECONNECTING; });
    assert(extra.join(target));
    until(host, extra, [&] { return extra.getPhase() == Phase::IDLE; });
    until(host, guest, playing);
    guest.leave();
    until(host, guest, [&] { return host.getPhase() == Phase::OPEN; });
    request();
    host.decide(true);
    until(host, guest, playing);
    host.suspend();
    host.poll(LanRoom::Clock::now() + 16s);
    assert(host.getPhase() == Phase::RECONNECTING);
    host.poll(LanRoom::Clock::now() + LanRoom::RESERVE_TIME + 1s);
    assert(host.getPhase() == Phase::OPEN);
    guest.leave();
    request();
    host.leave();
    until(host, guest, [&] { return guest.getPhase() == Phase::IDLE; });
}

}  // namespace

// Only the OS discovery callback is simulated. Transport uses two actual TCP peers.
void lan::changeService(DiscoveryEnum, int current, const std::string&, int) { generation = current; }

int main() {
    checkDirectory();
    checkRoom();
}
