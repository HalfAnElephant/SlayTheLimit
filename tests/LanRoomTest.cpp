#include "network/Discovery.h"
// 通过模拟发现回调和本机连接检查房间状态。可验证旧轮次过滤与消息处理，跨设备组网仍取决于真实平台的发现服务和网络权限。
#include "network/FrameCodec.h"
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
    setDiscovery(DiscoveryEnum::BROWSE);
    serviceChanged(generation, "SLT1-123456", "192.168.1.4", 55432);
    serviceChanged(generation, "SLT1-123456", "192.168.1.7", 55432);
    serviceChanged(generation, "SLT1-456789", "172.16.1.5", 53400);
    serviceChanged(generation, "SLT1-999999", "203.0.113.2", 53400);
    serviceChanged(generation, "SLT1-999999", "172.32.0.2", 53400);
    serviceChanged(generation, "SLT1-999999", "192.168.0.2", 65536);
    serviceChanged(generation, "SLT1-bad-id", "192.168.0.2", 53400);
    serviceChanged(generation, "SLT2-123456", "192.168.0.2", 53400);
    auto rooms = getDirectory().rooms;
    assert(rooms.size() == 2 && rooms.front().address == "192.168.1.7");
    serviceChanged(generation, "SLT1-123456", "", 0);
    assert(getDirectory().rooms.size() == 1);
    int before = generation;
    setDiscovery(DiscoveryEnum::STOP);
    serviceFailed(before);
    serviceChanged(before, "SLT1-123456", "192.168.1.4", 55432);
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
        assert(!host.canSendFrame());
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
    auto playing = [&] { return guest.getPhase() == Phase::PLAYING && host.canSendFrame(); };
    until(host, guest, playing);
    assert(extra.join(target));
    until(host, extra, [&] { return extra.getPhase() == Phase::IDLE; });
    assert(playing());

    unsigned revision = 1;
    std::string data;
    FrameSound sound;
    host.sendFrame(3, {});
    host.sendFrame(0, "invalid");
    assert(host.canSendFrame());
    host.sendFrame(0, {});
    until(host, guest, [&] { return guest.takeFrame(revision, data, sound); });
    assert(revision == 0 && data.empty());
    until(host, guest, playing);
    std::string frame(800000, '\0');
    frame.back() = 'x';
    host.sendFrame(7, frame, {3, 0x10002});
    assert(!host.canSendFrame());
    until(host, guest, [&] { return guest.takeFrame(revision, data, sound); });
    assert(revision == 7 && data == frame);
    assert(sound.music == 3 && sound.effects == 0x10002);
    until(host, guest, playing);
    host.sendFrame(8, "fresh");
    until(host, guest, [&] { return guest.takeFrame(revision, data, sound); });
    assert(revision == 8 && data == "fresh" && sound.music == 0 && sound.effects == 0);
    guest.sendTouch({'D', 7, 1920, 0});
    guest.sendTouch({'K', 7, 0, 0});
    for (char action : {'D', 'M', 'U'}) {
        guest.sendTouch({action, 7, 1919, 1079});
        TouchInput input{};
        until(host, guest, [&] { return host.takeTouch(input); });
        assert(input.action == action && input.x == 1919 && input.y == 1079 && input.revision == 7);
    }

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
    assert(host.getPhase() == Phase::OPEN);
    guest.leave();
    request();
    host.leave();
    until(host, guest, [&] { return guest.getPhase() == Phase::IDLE; });
}

#ifdef TEST_FRAME_CODEC
void checkImages() {
    Pixels rgba(16 * 9 * 4, 255);
    // 红色左上角、蓝色右下角，可以同时识别方向和通道顺序。
    rgba[1] = rgba[2] = 0;
    rgba[rgba.size() - 4] = rgba[rgba.size() - 3] = 0;
    assert(compressFrame(rgba, 1920, 1080).empty());
    auto encoded = compressFrame(rgba, 16, 9);
    assert(!encoded.empty());
    auto decoded = expandFrame(encoded);
    assert(decoded.size() == FRAME_WIDTH * FRAME_HEIGHT * 4);
    const auto end = decoded.size() - 4;
    assert(decoded[0] > 248 && decoded[1] < 8 && decoded[2] < 8 && decoded[3] == 255);
    assert(decoded[end] < 8 && decoded[end + 1] < 8 && decoded[end + 2] > 248 && decoded[end + 3] == 255);
    assert(expandFrame("invalid").empty());
    assert(expandFrame(encoded.substr(0, 8)).empty());
    assert(expandFrame(std::string(LanRoom::MAX_FRAME + 1, 'x')).empty());
}
#endif
}  // namespace

// Only the OS discovery callback is simulated. Transport uses two actual TCP peers.
void lan::changeService(DiscoveryEnum, int current, const std::string&, int) { generation = current; }

int main() {
    checkDirectory();
    checkRoom();
#ifdef TEST_FRAME_CODEC
    checkImages();
#endif
}
