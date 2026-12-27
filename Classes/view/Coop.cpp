#include "view/Coop.h"
// 浏览器操作经输入分发进入本地界面。区分协作输入与本机输入，能让上层识别操作来源，无需复制一套出牌逻辑。
#include "scenes/BattleScene.h"
#include "scenes/RouteMapScene.h"
#include "view/SharedGame.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>

USING_NS_CC;

namespace {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Key = EventKeyboard::KeyCode;
unsigned long long revision = 1;
Clock::time_point lastFrame;
bool capturing = false;
bool browserInput = false;

// 和本地输入共用事件分发，客机不能调用调试键或直接修改存档。
void dispatchInput(std::istream& input) {
    std::string action;
    if (!(input >> action)) return;
    auto director = Director::getInstance();
    if (action == "click") {
        int x, y;
        if (!(input >> x >> y) || x < 0 || x > 10000 || y < 0 || y > 10000) return;
        auto view = director->getOpenGLView();
        auto size = view->getFrameSize();
        float px = x * size.width / 10000;
        float py = y * size.height / 10000;
        intptr_t finger = 822;
        view->handleTouchesBegin(1, &finger, &px, &py);
        view->handleTouchesEnd(1, &finger, &px, &py);
    } else if (action == "up" || action == "down") {
        EventMouse scroll(EventMouse::MouseEventType::MOUSE_SCROLL);
        scroll.setScrollData(0, action == "up" ? 6 : -6);
        director->getEventDispatcher()->dispatchEvent(&scroll);
    } else {
        static const std::map<std::string, Key> keys = {
            {"cancel", Key::KEY_ESCAPE}, {"deck", Key::KEY_C}, {"map", Key::KEY_M},
            {"focus", Key::KEY_HOME}, {"log", Key::KEY_L}, {"draw", Key::KEY_A},
            {"discard", Key::KEY_D}, {"exhaust", Key::KEY_X}, {"end", Key::KEY_E}};
        auto key = keys.find(action);
        if (key == keys.end()) return;
        EventKeyboard event(key->second, true);
        director->getEventDispatcher()->dispatchEvent(&event);
    }
}

void updateRoom(const fs::path& room) {
    std::error_code error;
    if (!fs::exists(room / "active", error)) return;
    auto scene = Director::getInstance()->getRunningScene();
    static Scene* previous = nullptr;
    if (previous != scene) {
        previous = scene;
        ++revision;
    }
    const std::string mode = dynamic_cast<RouteMapScene*>(scene) ? "map" :
        dynamic_cast<BattleScene*>(scene) ? "battle" :
        scene && scene->getName() == "mirrorChallenge" ? "mirror" : "title";
    const bool playable = mode != "title";
    auto command = room / "command";
    if (std::ifstream input{command}) {
        unsigned long long expected;
        if (playable && input >> expected && expected == revision &&
            Clock::now() - lastFrame < std::chrono::seconds(2)) {
            ++revision;
            browserInput = true;
            dispatchInput(input);
            browserInput = false;
        }
        input.close();
        fs::remove(command, error);
        return;
    }
    if (capturing || !fs::remove(room / "request", error)) return;
    capturing = true;
    const auto id = playable ? revision : 0;
    const auto started = Clock::now();
    auto path = (room / "next.png").generic_u8string();
    utils::captureScreen([room, id, started, mode](bool ok, const std::string&) {
        std::error_code error;
        if (ok && (!id || id == revision)) {
            fs::rename(room / "next.png", room / ("frame-" + std::to_string(id) + "-" + mode + ".png"), error);
            if (!error) lastFrame = started;
        }
        capturing = false;
    }, std::string(path.begin(), path.end()));
}
}  // namespace

bool isCoopInput() { return browserInput || lan::isPartnerInput(); }

void startCoop() {
#ifdef _WIN32
    const auto directory = _wgetenv(L"SLAY_COOP_DIR");
#else
    const auto directory = std::getenv("SLAY_COOP_DIR");
#endif
    if (!directory) return startLanLobby();
    auto director = Director::getInstance();
    auto events = director->getEventDispatcher();
    // 房主操作后，旧画面上的指令失效。
    auto touch = EventListenerTouchOneByOne::create();
    touch->onTouchBegan = [](Touch*, Event*) { ++revision; return false; };
    events->addEventListenerWithFixedPriority(touch, -100);
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [](Key, Event*) { ++revision; };
    events->addEventListenerWithFixedPriority(keyboard, -100);
    auto mouse = EventListenerMouse::create();
    mouse->onMouseScroll = [](EventMouse*) { ++revision; };
    events->addEventListenerWithFixedPriority(mouse, -100);
    director->getScheduler()->schedule([room = fs::path(directory)](float) {
        updateRoom(room);
    }, director, .1f, false, "coop");
}
