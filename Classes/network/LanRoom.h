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

// 操作类型、版本和坐标组成一次输入。网络有延迟，只有知道玩家看到的画面版本，主机才有依据判断坐标是否仍对应同一操作。
struct TouchInput {
    char action;
    unsigned revision;
    int x;
    int y;
};

// 音乐状态和音效标记跟随画面传递，接收端用本地资源播放。记录数值避免在每帧中重复搬运音频内容。
struct FrameSound {
    unsigned music = 0;
    unsigned effects = 0;
};

// 所有套接字均为非阻塞。每帧轮询一次，不在网络回调中操作场景。
// 房间把连接、收发与阶段放在同一个生命周期内。析构负责清理，禁止复制可以避免两个对象同时管理同一连接并重复释放。
// steady_clock 适用于测量间隔，系统时间校准不应影响超时。MAX_FRAME 属于协议限制，static constexpr 让各实例共享这个上限。
// 网络阶段与场景分开，测试可以只创建房间、推进收发并检查结果，独立于渲染循环。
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
    // string_view 只借用字节。若发送要跨越本次调用，待发送缓冲区需要持有内容，不能只保留视图。
    void sendFrame(unsigned revision, std::string_view jpeg, FrameSound sound = {});
    void sendTouch(TouchInput input);
    bool takeTouch(TouchInput& input);
    // 三个可写引用一次交回同一帧的数据。取走缓存会改变房间状态，与只读的 canSendFrame 有不同的 const 要求。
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
