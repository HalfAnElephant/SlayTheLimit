#include "network/LanRoom.h"
// 收发以连接阶段和缓冲区进度为依据。一次网络读取可能只包含部分消息，也可能带来后续数据，消息边界要由协议判断。

#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstring>
#include <random>
#include <utility>

namespace lan {
namespace {
using namespace std::chrono_literals;
using Socket = decltype(::socket(AF_INET, SOCK_STREAM, 0));
constexpr Socket INVALID = static_cast<Socket>(-1);
constexpr int HEADER = 12;
constexpr int TOKEN_SIZE = 16;

#ifdef _WIN32
using Length = int;
bool socketsReady() {
    static const bool ready = [] { WSADATA data{}; return WSAStartup(MAKEWORD(2, 2), &data) == 0; }();
    return ready;
}
bool wouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
void closeSocket(Socket fd) { closesocket(fd); }
#else
using Length = socklen_t;
bool socketsReady() { return true; }
bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR; }
void closeSocket(Socket fd) { close(fd); }
#endif

bool configure(Socket fd) {
    if (fd == INVALID) return false;
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof(one));
#ifdef _WIN32
    u_long enabled = 1;
    return ioctlsocket(fd, FIONBIO, &enabled) == 0;
#else
#ifdef SO_NOSIGPIPE
    if (setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one)) != 0) return false;
#endif
    return fcntl(fd, F_SETFL, O_NONBLOCK) == 0;
#endif
}

int writeSocket(Socket fd, const char* bytes, int size) {
#ifdef MSG_NOSIGNAL
    return static_cast<int>(::send(fd, bytes, size, MSG_NOSIGNAL));
#else
    return static_cast<int>(::send(fd, bytes, size, 0));
#endif
}

unsigned readInt(const char* data) {
    uint32_t value;
    std::memcpy(&value, data, sizeof(value));
    return ntohl(value);
}

void appendInt(std::string& data, unsigned value) {
    uint32_t number = htonl(value);
    data.append(reinterpret_cast<const char*>(&number), sizeof(number));
}
}  // namespace

bool isLocalAddress(const std::string& address) {
    in_addr ip{};
    if (address.find('\0') != std::string::npos || inet_pton(AF_INET, address.c_str(), &ip) != 1) return false;
    const auto v = ntohl(ip.s_addr);
    return (v >> 24) == 10 || (v >> 20) == 0xac1 || (v >> 16) == 0xc0a8 ||
           (v >> 16) == 0xa9fe || v == 0x7f000001;
}

bool isValidRoom(const RoomInfo& room) {
    return room.id >= 100000 && room.id <= 999999 && room.port >= 1024 &&
           room.port <= 65535 && isLocalAddress(room.address);
}

LanRoom::~LanRoom() { disconnect(); if (isHost()) closeSocket(listener); }

void LanRoom::disconnect() {
    if (connection != INVALID) closeSocket(connection);
    connection = INVALID;
    incoming.clear();
    outgoing.clear();
    sent = 0;
    frame.clear();
    frameSound = {};
    hasFrame = awaitingFrameAck = false;
    touch = {};
    peer.clear();
}

void LanRoom::finish(const std::string& reason) {
    disconnect();
    if (isHost()) closeSocket(listener);
    listener = INVALID;
    phase = PhaseEnum::IDLE;
    room = {};
    reserved = false;
    token.clear();
    message = reason;
}

void LanRoom::leave() {
    if (connection != INVALID && phase != PhaseEnum::CONNECTING) send('L');
    finish({});
}

bool LanRoom::create() {
    leave();
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    Length size = sizeof(address);
    if (socketsReady()) listener = ::socket(AF_INET, SOCK_STREAM, 0);
    if (!configure(listener) || bind(listener, reinterpret_cast<sockaddr*>(&address), size) != 0 ||
        listen(listener, 4) != 0 || getsockname(listener, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        finish("无法建立房间，请检查网络权限后重试");
        return false;
    }
    room.id = 100000 + std::random_device{}() % 900000;
    room.port = ntohs(address.sin_port);
    phase = PhaseEnum::OPEN;
    return true;
}

bool LanRoom::join(const RoomInfo& destination) {
    leave();
    if (!socketsReady() || !isValidRoom(destination)) {
        finish("房间地址已失效，请刷新列表");
        return false;
    }
    room = destination;
    std::random_device random;
    for (int i = 0; i < TOKEN_SIZE / 4; ++i) appendInt(token, random());
    connectToHost(Clock::now());
    return phase != PhaseEnum::IDLE;
}

unsigned LanRoom::getPairNumber() const {
    return token.size() == TOKEN_SIZE ? 1000 + readInt(token.data()) % 9000 : 0;
}

void LanRoom::connectToHost(Clock::time_point now) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(room.port));
    inet_pton(AF_INET, room.address.c_str(), &address.sin_addr);
    connection = ::socket(AF_INET, SOCK_STREAM, 0);
    phase = PhaseEnum::CONNECTING;
    if (!configure(connection) ||
        (::connect(connection, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 && !wouldBlock())) {
        lost(now);
        return;
    }
    deadline = now + 5s;
}

void LanRoom::acceptPeer(Clock::time_point now) {
    sockaddr_in address{};
    Length size = sizeof(address);
    Socket candidate = accept(listener, reinterpret_cast<sockaddr*>(&address), &size);
    if (candidate == INVALID) return;
    char ip[INET_ADDRSTRLEN]{};
    if (!configure(candidate) || !inet_ntop(AF_INET, &address.sin_addr, ip, sizeof(ip)) || !isLocalAddress(ip)) {
        closeSocket(candidate);
    } else if (connection != INVALID) {
        writeSocket(candidate, "SL1B\0\0\0\0\0\0\0\0", HEADER);
        closeSocket(candidate);
    } else {
        connection = candidate;
        peer = ip;
        phase = PhaseEnum::HANDSHAKE;
        deadline = now + 3s;
        lastRead = lastWrite = now;
    }
}

void LanRoom::decide(bool allow) {
    if (!isHost() || phase != PhaseEnum::PENDING) return;
    if (allow) {
        phase = PhaseEnum::PLAYING;
        message.clear();
        reserved = false;
        send('Y');
    } else {
        send('N');
        disconnect();
        phase = PhaseEnum::OPEN;
        token.clear();
        message = "已拒绝申请，正在等待其他队友";
    }
}

void LanRoom::lost(Clock::time_point now) {
    disconnect();
    if (phase == PhaseEnum::PLAYING) {
        reserved = true;
        reserveUntil = now + 15s;
    }
    if (reserved && now < reserveUntil) {
        phase = PhaseEnum::RECONNECTING;
        retryAt = now + 800ms;
        message = isHost() ? "队友掉线，正在保留席位" : "连接中断，正在尝试重连";
    } else if (isHost()) {
        reserved = false;
        token.clear();
        phase = PhaseEnum::OPEN;
        message = "席位已开放，等待队友加入";
    } else {
        finish("连接已断开，请刷新房间列表后重新加入");
    }
}

void LanRoom::suspend() {
    if (connection != INVALID) lost(Clock::now());
}

// 固定报头为版本、消息类型和两个网络序整数。只有加入请求和画面携带正文。
void LanRoom::send(char type, unsigned revision, unsigned value, std::string_view data) {
    if (connection == INVALID) return;
    if (type) {
        outgoing.append("SL1");
        outgoing.push_back(type);
        appendInt(outgoing, revision);
        appendInt(outgoing, value);
        if (!data.empty()) outgoing.append(data);
    }
    if (outgoing.empty()) return;
    int written = writeSocket(connection, outgoing.data() + sent, static_cast<int>(outgoing.size() - sent));
    if (written < 0 && wouldBlock()) return;
    if (written <= 0) { lost(Clock::now()); return; }
    lastWrite = Clock::now();
    sent += written;
    if (sent == outgoing.size()) {
        sent = 0;
        outgoing.clear();
    }
}

bool LanRoom::canSendFrame() const {
    return isHost() && phase == PhaseEnum::PLAYING && outgoing.empty() && !awaitingFrameAck;
}

void LanRoom::sendFrame(unsigned revision, std::string_view jpeg, FrameSound sound) {
    if (!canSendFrame() || jpeg.size() > MAX_FRAME || (revision == 0) != jpeg.empty()) return;
    if (revision) send('S', sound.music, sound.effects);
    if (connection == INVALID) return;
    awaitingFrameAck = true;
    frameDeadline = Clock::now() + 7s;
    send('F', revision, static_cast<unsigned>(jpeg.size()), jpeg);
}

bool LanRoom::takeFrame(unsigned& revision, std::string& jpeg, FrameSound& sound) {
    if (!hasFrame) return false;
    revision = frameRevision;
    jpeg = std::move(frame);
    sound = std::exchange(frameSound, FrameSound{});
    hasFrame = false;
    send('A');
    return phase == PhaseEnum::PLAYING;
}

void LanRoom::sendTouch(TouchInput input) {
    if (isHost() || phase != PhaseEnum::PLAYING || outgoing.size() > 4096 ||
        !input.revision || input.x < 0 || input.x >= 1920 || input.y < 0 || input.y >= 1080 ||
        std::string_view("DMUC").find(input.action) == std::string_view::npos) return;
    send(input.action, input.revision, (static_cast<unsigned>(input.x) << 16) | input.y);
}

bool LanRoom::takeTouch(TouchInput& input) {
    if (!touch.action) return false;
    input = touch;
    touch = {};
    return true;
}

bool LanRoom::readMessage(Clock::time_point now) {
    if (incoming.size() < HEADER) return false;
    const char type = incoming[3];
    const auto revision = readInt(incoming.data() + 4);
    const auto value = readInt(incoming.data() + 8);
    const auto size = type == 'F' || type == 'J' ? value : 0;
    if (!incoming.starts_with("SL1") || (type == 'J' && (!isHost() || size != TOKEN_SIZE)) ||
        (type == 'F' && (isHost() || phase != PhaseEnum::PLAYING || size > MAX_FRAME ||
                         (revision == 0) != (size == 0)))) {
        lost(now);
        return false;
    }
    if (incoming.size() < HEADER + size) return false;
    if (type == 'L') {
        if (!isHost()) finish("房主已解散房间");
        else {
            disconnect();
            phase = reserved ? PhaseEnum::RECONNECTING : PhaseEnum::OPEN;
            if (!reserved) { token.clear(); message = "队友已离开，席位已开放"; }
        }
        return false;
    }
    if (type == 'J' && phase == PhaseEnum::HANDSHAKE) {
        auto key = incoming.substr(HEADER, TOKEN_SIZE);
        if (revision != room.id || (reserved && token != key)) {
            send('B');
            lost(now);
            return false;
        }
        token = key;
        phase = PhaseEnum::PENDING;
        deadline = now + 30s;
        if (reserved) decide(true);
        else send('W');
    } else if (type == 'B' && !isHost() && phase == PhaseEnum::HANDSHAKE) {
        if (reserved) lost(now);
        else finish("房间已满或已失效，请选择其他房间");
        return false;
    } else if (type == 'W' && !isHost() && phase == PhaseEnum::HANDSHAKE) {
        phase = PhaseEnum::PENDING;
        deadline = now + 32s;
    } else if (type == 'N' && !isHost() && phase == PhaseEnum::PENDING) {
        finish("房主未同意加入，请核对房间号");
        return false;
    } else if (type == 'Y' && !isHost() && (phase == PhaseEnum::PENDING ||
               (reserved && phase == PhaseEnum::HANDSHAKE))) {
        reserved = false;
        phase = PhaseEnum::PLAYING;
        message.clear();
    } else if (type == 'S' && !isHost() && phase == PhaseEnum::PLAYING) {
        frameSound = {revision, value};
    } else if (type == 'F' && !hasFrame) {
        frame.assign(incoming, HEADER, size);
        frameRevision = revision;
        hasFrame = true;
    } else if (type == 'A' && isHost() && awaitingFrameAck) {
        awaitingFrameAck = false;
    } else if (isHost() && phase == PhaseEnum::PLAYING && revision &&
               std::string_view("DMUC").find(type) != std::string_view::npos &&
               (value >> 16) < 1920 && (value & 65535) < 1080) {
        touch = {type, revision, static_cast<int>(value >> 16), static_cast<int>(value & 65535)};
    } else if (type != 'P') {
        lost(now);
        return false;
    }
    if (connection == INVALID) return false;
    incoming.erase(0, HEADER + size);
    lastRead = now;
    return true;
}

void LanRoom::poll(Clock::time_point now) {
    if (phase == PhaseEnum::IDLE) return;
    if (reserved && now >= reserveUntil) { lost(now); return; }
    if (isHost()) acceptPeer(now);
    else if (phase == PhaseEnum::RECONNECTING && now >= retryAt) connectToHost(now);
    if (connection == INVALID) return;
    if (phase == PhaseEnum::CONNECTING) {
#ifndef _WIN32
        if (connection >= FD_SETSIZE) { lost(now); return; }
#endif
        fd_set writable, errors;
        FD_ZERO(&writable);
        FD_SET(connection, &writable);
        errors = writable;
        timeval immediate{};
        int result = select(static_cast<int>(connection + 1), nullptr, &writable, &errors, &immediate);
        if (result < 0 || now >= deadline) { lost(now); return; }
        if (!result) return;
        int error = 0;
        Length len = sizeof(error);
        if (getsockopt(connection, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &len) || error) {
            lost(now);
            return;
        }
        phase = PhaseEnum::HANDSHAKE;
        lastRead = lastWrite = now;
        deadline = now + 5s;
        send('J', room.id, TOKEN_SIZE, token);
    }
    if (connection == INVALID) return;
    if (((phase == PhaseEnum::PENDING || phase == PhaseEnum::HANDSHAKE) && now >= deadline) ||
        now - lastRead > 7s || (awaitingFrameAck && now >= frameDeadline)) {
        if (phase == PhaseEnum::PENDING && isHost()) decide(false);
        else lost(now);
        return;
    }
    send(outgoing.empty() && now - lastWrite >= 1s ? 'P' : 0);
    if (connection == INVALID) return;
    char bytes[32768];
    for (int i = 0; i < 16; ++i) {
        int n = static_cast<int>(recv(connection, bytes, sizeof(bytes), 0));
        if (n < 0 && wouldBlock()) break;
        if (n <= 0) {
            // 对方可能在发送最后一条离开或拒绝消息后立即关闭套接字。
            if (i > 0) break;
            lost(now);
            return;
        }
        incoming.append(bytes, n);
        if (incoming.size() > (isHost() ? 8192 : MAX_FRAME + sizeof(bytes))) { lost(now); return; }
        if (isHost()) break;
    }
    for (int i = 0; i < 32 && !touch.action && !hasFrame; ++i) {
        if (!readMessage(now)) break;
    }
}
}  // namespace lan
