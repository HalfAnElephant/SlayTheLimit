#include "view/Coop.h"
// 大厅负责把房间发现结果变成可选项。列表刷新和实际连接发生在不同时间，看到房间并不保证连接时服务仍在线。

#include "components/ToolKits.h"
#include "network/Discovery.h"
#include "view/SceneSwitch.h"
#include "network/LanRoom.h"

namespace {
using namespace TOOLKITS;
using namespace lan;
using Phase = PhaseEnum;
using Style = ButtonStyleEnum;

LanRoom room;
DiscoveryEnum discovery = DiscoveryEnum::STOP;
Directory directory;
Phase shown = Phase::IDLE;
bool visible = false;
int page = 0;
constexpr int ROWS = 4;

bool gameplay(Scene& scene) {
    return scene.getName() == "duo";
}

void syncDiscovery() {
    auto next = DiscoveryEnum::STOP;
    if (room.getPhase() == Phase::OPEN) next = DiscoveryEnum::PUBLISH;
    if (visible && room.getPhase() == Phase::IDLE) next = DiscoveryEnum::BROWSE;
    if (next == discovery) return;
    discovery = next;
    setDiscovery(next, room.getRoom());
}

void hide(Scene& scene) {
    visible = false;
    if (auto layer = scene.getChildByName("lanLobby")) layer->removeFromParent();
    syncDiscovery();
}

void render(Scene& scene);

void leave(Scene& scene) {
    room.leave();
    page = 0;
    if (auto badge = scene.getChildByName("lanStatus")) badge->removeFromParent();
    if (gameplay(scene)) Director::getInstance()->replaceScene(SceneSwitch::createScene());
    else render(scene);
}

void confirmLeave(Scene& scene, Node& layer) {
    if (layer.getChildByName("confirmLeave")) return;
    auto overlay = addOverlay(layer, 176);
    overlay->setName("confirmLeave");
    auto panel = addPanel(*overlay, {960, 540}, {1060, 440});
    addHeading(*panel, room.isHost() ? "解散房间？" : "离开房间？", {530, 365});
    addLabel(*panel, room.isHost() ? "双人局将结束，单人存档不受影响。" : "退出后将腾出席位，单人存档不受影响。",
             32, {530, 231}, TEXT_COLOR, true);
    addButton(*panel, "确定", {738, 105}, {345, 94}, [&scene] { leave(scene); }, 34);
    auto cancel = [overlay] { overlay->removeFromParent(); };
    addButton(*panel, "取消", {322, 105}, {345, 94}, cancel, 34, Style::BACK);
    onEscape(*overlay, cancel);
}

void roomList(Scene& scene, Node& layer) {
    auto panel = addPanel(layer, {960, 532}, {1590, 890});
    addHeading(*panel, "局域网 · 双人合作", {795, 837}, 810, 110);
    addLabel(*panel, "可加入的房间  ·  " + std::to_string(directory.rooms.size()), 39, {104, 701}, ACCENT);
    addButton(*panel, "刷新", {949, 701}, {239, 92}, [&scene] {
        page = 0;
        setDiscovery(DiscoveryEnum::BROWSE);
        render(scene);
    }, 33, Style::BACK);
    addButton(*panel, "创建房间", {1305, 701}, {353, 96}, [&scene] {
        room.create();
        render(scene);
    }, 36, Style::PRIMARY);
    const int count = static_cast<int>(directory.rooms.size());
    const int pages = std::max(1, (count + ROWS - 1) / ROWS);
    page = std::clamp(page, 0, pages - 1);
    if (!count) {
        addArt(*panel, "ui/compass.png", {795, 529}, {155, 155});
        addLabel(*panel, directory.failed ? "无法搜索附近的房间" : "正在自动查找房间", 42,
                 {795, 392}, ACCENT, true);
        addLabel(*panel, "请连接同一个 Wi-Fi，允许本地网络访问，并确认路由器允许设备互访。",
                 31, {795, 302}, TEXT_COLOR, true);
    }
    for (int row = 0; row < ROWS && page * ROWS + row < count; ++row) {
        const auto item = directory.rooms[page * ROWS + row];
        const float y = 575.f - row * 110;
        auto line = DrawNode::create();
        line->drawLine({97, y + 54}, {1492, y + 54}, DIM);
        panel->addChild(line);
        addArt(*panel, "ui/tower.png", {149, y}, {78, 78});
        addLabel(*panel, "房间  " + std::to_string(item.id), 37, {235, y}, TEXT_COLOR);
        addLabel(*panel, item.address, 31, {610, y}, SUBTLE);
        addLabel(*panel, "1 / 2", 34, {1016, y}, ACCENT);
        addButton(*panel, "加入房间", {1305, y}, {350, 88}, [&scene, item] {
            room.join(item);
            render(scene);
        }, 34);
    }
    auto message = room.getMessage();
    addLabel(*panel, message.empty() ? "同一局域网内合作。两人各自选角、持牌、出牌。" : message,
             28, {795, 153}, message.empty() ? SUBTLE : Color4B(157, 63, 31, 255), true);
    auto close = [&scene] { hide(scene); };
    addButton(*panel, "返回标题", {263, 78}, {330, 88}, close, 32, Style::BACK);
    onEscape(layer, close);
    if (pages > 1) {
        auto previous = addButton(*panel, "上一页", {870, 78}, {250, 86}, [&scene] { --page; render(scene); });
        addLabel(*panel, std::to_string(page + 1) + " / " + std::to_string(pages), 31, {1115, 78}, TEXT_COLOR, true);
        auto next = addButton(*panel, "下一页", {1358, 78}, {250, 86}, [&scene] { ++page; render(scene); });
        if (!page) disableButton(previous);
        if (page + 1 == pages) disableButton(next);
    }
}

void hostPanel(Scene& scene, Node& layer) {
    auto panel = addPanel(layer, {960, 535}, {1450, 800});
    auto phase = room.getPhase();
    const bool connected = phase == Phase::PLAYING;
    const bool pending = phase == Phase::PENDING;
    addHeading(*panel, "房间  " + std::to_string(room.getRoom().id), {725, 743}, 800, 108);
    auto seat = [panel](float x, const char* icon, const std::string& text) {
        addArt(*panel, icon, {x, 568}, {162, 162});
        addLabel(*panel, text, 36, {x, 442}, ACCENT, true);
    };
    seat(410, "ui/tower.png", "房主  ·  你");
    seat(1040, connected || pending ? "ui/shard.png" : "ui/compass.png",
         pending ? "待确认  ·  " + room.getPeer() : connected ? "队友  ·  已连接" :
         phase == Phase::RECONNECTING ? "保留席位  ·  " + std::to_string(LanRoom::RESERVE_TIME.count()) + " 秒" : "等待队友  ·  1 / 2");
    divider(*panel, {725, 384}, 1160);
    if (pending) {
        addLabel(*panel, "请和队友核对申请编号  " + std::to_string(room.getPairNumber()), 40,
                 {725, 329}, TEXT_COLOR, true);
        addLabel(*panel, "同意后，队友能加入双人局并操作右侧角色。申请将在 30 秒后过期。",
                 30, {725, 241}, SUBTLE, true);
        auto decide = [&scene](bool allow) {
            room.decide(allow);
            render(scene);
        };
        addButton(*panel, "拒绝", {435, 112}, {400, 100}, [decide] { decide(false); }, 36, Style::BACK);
        addButton(*panel, "同意加入", {1015, 112}, {400, 100}, [decide] { decide(true); }, 36, Style::PRIMARY);
        onEscape(layer, [decide] { decide(false); });
        return;
    }
    const bool playing = gameplay(scene);
    auto text = connected ? (playing ? "双方独立操作，房间菜单仅在本机显示。" :
        "选择双人训练或远征，双方选角并准备后自动开战。") :
        directory.failed ? "房间发布失败，请检查本地网络权限后重新建房。" :
        "请队友在同一 Wi-Fi 下打开双人合作，按上方房间号加入。";
    fittedLabel(*panel, text, 34, {725, 326}, {1280, 79});
    fittedLabel(*panel, connected ? "房主操作左侧，队友操作右侧。各自出牌，双方结束回合后敌人行动。" :
             room.getMessage().empty() ? "请只同意认识的队友加入。双人局不覆盖单人存档。" :
             room.getMessage(), 29, {725, 243}, {1280, 80}, SUBTLE);
    auto back = [&scene] { hide(scene); };
    addButton(*panel, "解散房间", {285, 110}, {343, 98}, [&scene, &layer] { confirmLeave(scene, layer); },
              33, Style::BACK);
    if (connected && !playing) {
        auto start = [&scene](bool training) {
            if (room.getPhase() != Phase::PLAYING) return;
            if (auto next = createDuoScene(room, training)) {
                hide(scene);
                Director::getInstance()->replaceScene(next);
            }
        };
        addButton(*panel, "双人训练", {725, 110}, {343, 98}, [start] { start(true); }, 33);
        addButton(*panel, "双人远征", {1165, 110}, {343, 98}, [start] { start(false); }, 33, Style::PRIMARY);
    } else {
        addButton(*panel, playing ? "返回游戏" : "收起房间", {1165, 110}, {343, 98}, back, 33, Style::PRIMARY);
    }
    onEscape(layer, back);
}

void render(Scene& scene) {
    syncDiscovery();
    shown = room.getPhase();
    directory = getDirectory();
    if (auto old = scene.getChildByName("lanLobby")) old->removeFromParent();
    auto layer = addOverlay(scene, shown == Phase::PLAYING && !room.isHost() ? 255 : 184);
    if (!gameplay(scene) && (room.isHost() || shown != Phase::PLAYING)) {
        addBackground(*layer, "cg/approaching-the-limit-tower.png");
        layer->addChild(LayerGradient::create({8, 21, 48, 95}, {9, 22, 47, 154}));
    }
    blockGameShortcuts(*layer);
    layer->setName("lanLobby");
    layer->setLocalZOrder(1000);
    if (shown == Phase::IDLE) {
        roomList(scene, *layer);
    } else if (room.isHost()) {
        hostPanel(scene, *layer);
    } else if (shown == Phase::PLAYING) {
        auto panel = addPanel(*layer, {960, 540}, {1280, 760});
        addHeading(*panel, "房间  " + std::to_string(room.getRoom().id), {640, 690});
        addLabel(*panel, gameplay(scene) ? "你操作右侧角色，左侧是房主。" : "已连接，等待房主选择训练或远征。",
                 36, {640, 555}, ACCENT, true);
        sound::addControls(*panel, 370);
        if (gameplay(scene)) {
            auto back = [&scene] { hide(scene); };
            addButton(*panel, "返回游戏", {640, 105}, {340, 86}, back);
            onEscape(*layer, back);
        }
        auto confirm = [&scene, layer] { confirmLeave(scene, *layer); };
        addButton(*layer, "离开房间", {1663, 1030}, {320, 84}, confirm, 31, Style::BACK);
        if (!gameplay(scene)) onEscape(*layer, confirm);
    } else {
        auto panel = addPanel(*layer, {960, 540}, {1290, 620});
        addHeading(*panel, "房间  " + std::to_string(room.getRoom().id), {645, 555}, 760, 102);
        addArt(*panel, "ui/compass.png", {645, 402}, {140, 140});
        addLabel(*panel, shown == Phase::PENDING ?
                 "等待房主确认  ·  申请编号  " + std::to_string(room.getPairNumber()) :
                 room.getMessage().empty() ? "正在连接房主" : room.getMessage(), 39, {645, 280}, ACCENT, true);
        addLabel(*panel, "加入后等待房主选择训练或远征，你在右侧选角并准备。", 30, {645, 199}, SUBTLE, true);
        auto cancel = [&scene] { leave(scene); };
        addButton(*panel, "取消连接", {645, 90}, {396, 98}, cancel, 34, Style::BACK);
        onEscape(*layer, cancel);
    }
}

void update(float) {
    auto scene = Director::getInstance()->getRunningScene();
    if (!scene) return;
    static bool sentIdle = false;
    static bool resumeGame = false;
    static Scene* lastScene = nullptr;
    if (!visible && !gameplay(*scene) && room.getPhase() == Phase::IDLE && lastScene == scene) return;
    lastScene = scene;
    room.poll();
    auto phase = room.getPhase();
    static Phase lastPhase = Phase::IDLE;
    const bool connected = phase == Phase::PLAYING && phase != lastPhase;
    // 给轻触和长按预览留出时间。持续按住时仍要处理另一端的操作。
    static auto lastReleased = LanRoom::Clock::now();
    const auto now = LanRoom::Clock::now();
    const bool released = Director::getInstance()->getOpenGLView()->getAllTouches().empty();
    if (released) lastReleased = now;
    const bool acceptInput = released || now - lastReleased >= std::chrono::milliseconds(600);
    if (phase != lastPhase) {
        if (phase == Phase::PENDING && room.isHost()) sound::play(sound::EffectEnum::REQUEST);
        if (phase == Phase::PLAYING) sound::play(sound::EffectEnum::REWARD);
        if (phase == Phase::RECONNECTING && lastPhase == Phase::PLAYING) sound::play(sound::EffectEnum::DENY);
        lastPhase = phase;
    }
    if (visible && !scene->getChildByName("lanLobby")) visible = false;
    syncDiscovery();
    const bool playing = gameplay(*scene);
    if (phase == Phase::OPEN || !playing) resumeGame = false;
    if (playing && phase == Phase::IDLE) {
        hide(*scene);
        Director::getInstance()->replaceScene(SceneSwitch::createScene());
        return;
    }
    if (playing && !visible && phase != Phase::PLAYING) {
        resumeGame = true;
        openLanLobby(*scene);
    }
    if (resumeGame && phase == Phase::PLAYING) {
        resumeGame = false;
        hide(*scene);
    }
    if (visible) {
        auto latest = getDirectory();
        if (shown != phase || latest.failed != directory.failed || latest.rooms != directory.rooms) {
            render(*scene);
        }
    }
    auto title = static_cast<ui::Button*>(scene->getChildByName("coopEntry"));
    auto badge = static_cast<ui::Button*>(scene->getChildByName("lanStatus"));
    if (!room.isHost()) {
        unsigned version;
        std::string data;
        if (phase == Phase::PLAYING && acceptInput && room.takeState(version, data)) {
            if (version) {
                auto game = playing ? scene : createDuoScene(room, false);
                if (!game || !receiveDuo(*game, version, data)) {
                    room.leave();
                    sound::play(sound::EffectEnum::DENY);
                    return;
                }
                if (!playing) {
                    hide(*scene);
                    Director::getInstance()->replaceScene(game);
                }
            } else if (playing) {
                hide(*scene);
                auto next = SceneSwitch::createScene();
                Director::getInstance()->replaceScene(next);
                openLanLobby(*next);
            }
        }
        if (badge) badge->removeFromParent();
        if (auto guide = scene->getChildByName("lanGuide")) guide->removeFromParent();
        if (title) title->setTitleText("双人合作");
        return;
    }
    const std::string status = phase == Phase::PENDING ? "入房申请" :
        phase == Phase::PLAYING ? "房间 2/2" : phase == Phase::RECONNECTING ? "重连中" : "房间 1/2";
    if (title) title->setTitleText(phase == Phase::PLAYING ? "双人已连接 · 房间" : status);
    auto guide = scene->getChildByName("lanGuide");
    if (title && !visible && phase == Phase::PLAYING) {
        if (!guide) {
            guide = addPanel(*scene, {1450, 868}, {850, 104});
            guide->setName("lanGuide");
            addLabel(*guide, "点右上角房间，选择双人训练或双人远征", 29, {425, 52}, TEXT_COLOR, true);
        }
    } else if (guide) guide->removeFromParent();
    if (playing) {
        if (!badge) {
            badge = addButton(*scene, status, {170, 1028}, {210, 72}, [scene] {
                openLanLobby(*scene);
            }, 28, Style::BACK);
            badge->setName("lanStatus");
            badge->setLocalZOrder(90);
        }
        badge->setTitleText(status);
    }
    if (connected || playing) sentIdle = false;
    if (phase == Phase::PLAYING) {
        if (playing) publishDuo(*scene, connected, acceptInput);
        else if (!sentIdle && room.canSendState()) {
            room.sendState(0, {});
            sentIdle = true;
        }
    }
}
}  // namespace

void startLanLobby() {
    auto director = Director::getInstance();
    director->getScheduler()->schedule(update, director, 0, false, "lanLobby");
}

void openLanLobby(cocos2d::Scene& scene) {
    visible = true;
    page = 0;
    render(scene);
}

void suspendLanLobby() {
    if (discovery != DiscoveryEnum::STOP) {
        discovery = DiscoveryEnum::STOP;
        setDiscovery(discovery);
    }
    room.suspend();
}
