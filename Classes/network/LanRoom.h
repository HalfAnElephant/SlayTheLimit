#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace lan {
// 房间编号标识会话，地址与端口用于实际连接。默认相等比较逐项检查，地址变化也会使两个记录不同。
struct RoomInfo {
    unsigned id = 0;
    std::string address;
    int port = 0;

    bool operator==(const RoomInfo&) const = default;
};

bool isLocalAddress(const std::string& address);
bool isValidRoom(const RoomInfo& room);

// 用互斥阶段表达当前允许的操作，避免多个开关组合出矛盾状态。
enum class PhaseEnum {
    IDLE, OPEN, CONNECTING, HANDSHAKE, PENDING, PLAYING, RECONNECTING
};

struct GameCommand {
    unsigned revision = 0;
    unsigned value = 0;
};

// 所有套接字均为非阻塞。每帧轮询一次，不在网络回调中操作场景。
// 房间把连接、收发与阶段放在同一个生命周期内。析构负责清理，禁止复制可以避免两个对象同时管理同一连接并重复释放。
// steady_clock 适用于测量间隔，系统时间校准不应影响超时。MAX_STATE 属于协议限制，static constexpr 让各实例共享这个上限。
// 网络阶段与场景分开，测试可以只创建房间、推进收发并检查结果，独立于渲染循环。
class LanRoom {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr unsigned MAX_STATE = 65536;
    static constexpr auto RESERVE_TIME = std::chrono::seconds(60);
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

    bool canSendState() const;
    void sendState(unsigned revision, std::string_view data);
    bool takeState(unsigned& revision, std::string& data);
    void sendCommand(GameCommand input);
    bool takeCommand(GameCommand& input);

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
    std::string token, peer, message, incoming, outgoing, state;
    std::size_t sent = 0;
    unsigned stateRevision = 0;
    GameCommand command{};
    bool hasState = false;
    bool awaitingStateAck = false;
    bool reserved = false;
    Clock::time_point lastRead, lastWrite, deadline, retryAt, reserveUntil, stateDeadline;

    void connectToHost(Clock::time_point now);
    void acceptPeer(Clock::time_point now);
    void disconnect();
    void lost(Clock::time_point now);
    void finish(const std::string& reason);
    void send(char type, unsigned revision = 0, unsigned value = 0, std::string_view data = {});
    bool readMessage(Clock::time_point now);
};
}  // namespace lan
