#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace lan {
struct RoomInfo {
    unsigned id = 0;
    std::string address;
    int port = 0;

    bool operator==(const RoomInfo&) const = default;
};

bool isLocalAddress(const std::string& address);
bool isValidRoom(const RoomInfo& room);

enum class PhaseEnum {
    IDLE, OPEN, CONNECTING, HANDSHAKE, PENDING, PLAYING, RECONNECTING
};

struct TouchInput {
    char action;
    unsigned revision;
    int x;
    int y;
};

struct FrameSound {
    unsigned music = 0;
    unsigned effects = 0;
};

// 所有套接字均为非阻塞。每帧轮询一次，不在网络回调中操作场景。
class LanRoom {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr unsigned MAX_FRAME = 1024 * 1024;
    LanRoom() = default;
    ~LanRoom();
    LanRoom(const LanRoom&) = delete;
    LanRoom& operator=(const LanRoom&) = delete;

    bool create();
    bool join(const RoomInfo& destination);
    void decide(bool allow);
    void leave();
    void poll(Clock::time_point now = Clock::now());
    void suspend();

    bool canSendFrame() const;
    void sendFrame(unsigned revision, std::string_view jpeg, FrameSound sound = {});
    void sendTouch(TouchInput input);
    bool takeTouch(TouchInput& input);
    bool takeFrame(unsigned& revision, std::string& jpeg, FrameSound& sound);

    bool isHost() const { return listener != INVALID; }
    PhaseEnum getPhase() const { return phase; }
    const RoomInfo& getRoom() const { return room; }
    const std::string& getMessage() const { return message; }
    const std::string& getPeer() const { return peer; }
    unsigned getPairNumber() const;

private:
#ifdef _WIN32
    using Socket = std::uintptr_t;
#else
    using Socket = int;
#endif
    static constexpr Socket INVALID = static_cast<Socket>(-1);
    Socket listener = INVALID;
    Socket connection = INVALID;
    PhaseEnum phase = PhaseEnum::IDLE;
    RoomInfo room;
    std::string token, peer, message, incoming, outgoing, frame;
    std::size_t sent = 0;
    unsigned frameRevision = 0;
    FrameSound frameSound;
    TouchInput touch{};
    bool hasFrame = false;
    bool awaitingFrameAck = false;
    bool reserved = false;
    Clock::time_point lastRead, lastWrite, deadline, retryAt, reserveUntil, frameDeadline;

    void connectToHost(Clock::time_point now);
    void acceptPeer(Clock::time_point now);
    void disconnect();
    void lost(Clock::time_point now);
    void finish(const std::string& reason);
    void send(char type, unsigned revision = 0, unsigned value = 0, std::string_view data = {});
    bool readMessage(Clock::time_point now);
};
}  // namespace lan
