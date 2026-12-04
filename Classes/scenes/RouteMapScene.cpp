#include "RouteMapScene.h"

#include "BattleScene.h"
#include "components/RouteTopbar.h"
#include "components/ToolKits.h"
#include "contents/RouteMapContent.h"
#include "ui/CocosGUI.h"
#include "view/SceneSwitch.h"
#include "storage/SaveStore.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <memory>
#include <utility>

USING_NS_CC;

namespace {

using RoomKind = RoomKindEnum;
using namespace TOOLKITS;

const RoomIcon& roomIcon(RoomKind kind) {
    return ROOM_ICONS[static_cast<std::size_t>(kind)];
}

Vec2 roomPosition(int row, int lane) {
    return {FIRST_LANE + lane * LANE_GAP, FIRST_ROW + row * FLOOR_GAP};
}

//下一次 init() 走恢复分支,用完清零
bool loadFromSave = false;
}  // namespace

/**
 * @brief 初始化 RouteMapScene 场景。
 * 该方法会创建场景的背景、面板、标签和按钮，并设置滚动视图和事件监听器。
 * @return 如果初始化成功，返回 true；否则返回 false。
 */
bool RouteMapScene::init() {
    if (!Scene::init()) {
        return false;
    }
    addBackground(*this, "route/map-background.png");

    auto panel = DrawNode::create();
    drawPanel(*panel, {54, 60}, {1394, 948}, Color4F(.03f, .085f, .11f, .40f),
              LINE);
    drawPanel(*panel, {1432, 60}, {1866, 948}, PANEL, LINE);
    addChild(panel);

    topbar = RouteTopbar::create(
        health, credits, preview ? "返回战斗" : "返回主菜单",
        [this] { focusCurrentFloor(true); },
        [this] {
            if (preview) {
                Director::getInstance()->popScene();
                return;
            }
            Director::getInstance()->replaceScene(SceneSwitch::createScene());
        });
    if (!topbar) {
        return false;
    }
    topbar->setAnchorPoint({0.0f, 1.0f});
    topbar->setPosition(0.0f, getContentSize().height);
    addChild(topbar, 10);

    addLabel(*this, "路线图例", 42, {1480, 888});
    for (std::size_t index = 1; index < ROOM_ICONS.size() - 1; ++index) {
        const auto& entry = ROOM_ICONS[index];
        const float y = 806.0f - 78.0f * static_cast<float>(index - 1);
        addArt(*this, entry.icon, {1508, y}, {56, 56});
        addLabel(*this, entry.label, 32, {1560, y}, SUBTLE);
    }
    addButton(*this, "查看首领", {1648, 266}, {336, 68},
              [this] { scroll->scrollToTop(.3f, true); });
    progress = addLabel(*this, "", 34, {1482, 188}, ACCENT);
    addLabel(*this, "滚轮 / 拖动查看路线", 28, {1482, 110}, SUBTLE);

    scroll = ui::ScrollView::create();
    scroll->setContentSize({MAP_WIDTH, MAP_HEIGHT});
    scroll->setAnchorPoint({0, 0});
    scroll->setPosition({54, 60});
    scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
    scroll->setBounceEnabled(false);
    addChild(scroll);

    auto mouse = EventListenerMouse::create();
    mouse->onMouseScroll = [this](EventMouse* event) {
        if (modal) {
            return;
        }
        const float range = scroll->getInnerContainerSize().height - MAP_HEIGHT;
        if (range <= 0) {
            return;
        }
        const float position = scroll->getInnerContainerPosition().y;
        const float delta = -std::clamp(event->getScrollY(), -12.0f, 12.0f) * 54;
        scroll->jumpToPercentVertical(
            std::clamp(100 + 100 * (position - delta) / range, 0.0f, 100.0f));
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse, this);

    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
        if (modal) {
            return;
        }
        if (preview && (key == EventKeyboard::KeyCode::KEY_M ||
                        key == EventKeyboard::KeyCode::KEY_ESCAPE)) {
            Director::getInstance()->popScene();
        } else if (key == EventKeyboard::KeyCode::KEY_HOME) {
            focusCurrentFloor(true);
        } else if (key == EventKeyboard::KeyCode::KEY_END) {
            scroll->scrollToTop(.3f, true);
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard,
                                                                 this);

    if (preview) {
        buildMap();
    }else if(loadFromSave){
        SaveData data;
        if(SaveStore::load(data) && restoreFromSave(data)){
            buildMap();
            pendingRewardResume = (position == SavePositionEnum::REWARD);
        }else{
            SaveStore::clear();//存档不存在或者坏了，直接开一局
            startRun();
        }
    }else {
        startRun();
    }
    return true;
}

void RouteMapScene::onEnter() {
    Scene::onEnter();
    TOOLKITS::fadeIn(this);

    if(pendingRewardResume){
        pendingRewardResume = false;
        // credits 在存档里已经发过，这里只重建选牌弹窗，不再加钱。
        // 用原版的三选一，避免恢复后玩家永久丢掉那张奖励牌。
        const auto kind = map.getFloors()[pendingFloor][pendingLane].kind;
        const int reward = kind == RoomKind::BOSS    ? 75
                         : kind == RoomKind::ELITE ? 32
                                                   : 17;
        showBattleReward(pendingFloor, pendingLane, reward);
    }
}

void RouteMapScene::startRun() {
    seed = std::random_device{}();
    random.seed(seed);
    // 整局共用一个出怪调度器，种子在这里定一次就不再变。
    // 之后所有出怪、每场战斗的敌人血量掷点，都从这一条随机流里取。
    director.emplace(seed);
    chapter = 0;
    maxHealth = createRole(RoleIdEnum::DEEP_SEEK)->getMaxHealth();
    health = maxHealth;
    credits = 99;
    deck = Battle::createStarterDeck();
    seenEvents.clear();
    finished = false;
    lost = false;
    loadChapter();
    position = SavePositionEnum::MAP;
    saveGame();
}

void RouteMapScene::loadChapter() {
    map = RouteMap(seed, chapter);
    // 换章只重置本章状态（前 3 场计数、本章 Boss），
    // 不重新播种：整局仍然共用一个随机引擎。
    if (director) {
        director->startChapter();
    }
    unknownRooms = {};
    pendingFloor = -1;
    pendingLane = -1;
    route.clear();
    buildMap();
}

void RouteMapScene::buildMap() {
    const auto& floors = map.getFloors();
    scroll->getInnerContainer()->removeAllChildren();
    scroll->setInnerContainerSize(
        {MAP_WIDTH, std::max(MAP_HEIGHT,
                             FIRST_ROW * 2 + (floors.size() - 1) * FLOOR_GAP)});
    roomButtons.assign(floors.size(), {});
    revealedRooms.assign(floors.size(), {});
    lines = DrawNode::create();
    scroll->addChild(lines);

    for (std::size_t row = 0; row < floors.size(); ++row) {
        const float y = roomPosition(static_cast<int>(row), 0).y;
        addLabel(*scroll, std::to_string(row + 1), 26, {44, y}, SUBTLE, true);
        for (int lane = 0; lane < RouteMap::LANES; ++lane) {
            const auto kind = floors[row][lane].kind;
            if (kind == RoomKind::INACTIVE) {
                continue;
            }
            const auto* icon = roomIcon(kind).icon;
            auto button = ui::Button::create(icon, icon, icon);
            const float size = kind == RoomKind::BOSS ? 156 : 96;
            button->setScale(size / button->getContentSize().width);
            button->setPosition(roomPosition(static_cast<int>(row), lane));
            button->setPropagateTouchEvents(true);
            button->addClickEventListener([this, row, lane](Ref*) {
                enterRoom(static_cast<int>(row), lane);
            });
            scroll->addChild(button);
            roomButtons[row][lane] = button;
            if (kind == RoomKind::BOSS) {
                addLabel(*scroll, CHAPTERS[chapter].boss, 34,
                         {button->getPositionX() + 102, y}, TEXT_COLOR);
            } else if (kind == RoomKind::REWARD) {
                addLabel(*scroll, "章节奖励", 30,
                         {button->getPositionX() + 64, y}, SUBTLE);
            }
        }
    }
    paintMap();
    focusCurrentFloor(false);
}

bool RouteMapScene::canEnter(int row, int lane) const {
    const auto& floors = map.getFloors();
    if (modal || pendingFloor >= 0 || finished ||
        row != static_cast<int>(route.size()) ||
        floors[row][lane].kind == RoomKind::INACTIVE) {
        return false;
    }
    return route.empty() || (floors[row - 1][route.back()].next & (1 << lane));
}

void RouteMapScene::paintMap() {
    const auto& floors = map.getFloors();
    topbar->setChapter(chapter + 1, CHAPTERS[chapter].title);
    topbar->setHealth(health, maxHealth);
    topbar->setCredits(credits);
    const auto floorCount = std::to_string(floors.size());
    progress->setString(lost            ? "本次旅程失败"
                        : finished      ? "限界塔已通关"
                        : route.empty() ? "入口 / 共 " + floorCount + " 层"
                                        : "第 " + std::to_string(route.size()) +
                                              " / " + floorCount + " 层");
    lines->clear();
    for (int row = 0; row < static_cast<int>(floors.size()); ++row) {
        const float y = roomPosition(row, 0).y;
        lines->drawSegment({78, y - 64}, {MAP_WIDTH - 44, y - 64}, .7f,
                           Color4F(.23f, .44f, .48f, .28f));
        for (int lane = 0; lane < RouteMap::LANES; ++lane) {
            if (!roomButtons[row][lane]) {
                continue;
            }
            const auto point = roomPosition(row, lane);
            const bool walked =
                row < static_cast<int>(route.size()) && route[row] == lane;
            for (int to = 0; to < RouteMap::LANES; ++to) {
                if (!(floors[row][lane].next & (1 << to))) {
                    continue;
                }
                const bool followed =
                    walked && row + 1 < static_cast<int>(route.size()) &&
                    route[row + 1] == to;
                const bool next = walked &&
                                  row + 1 == static_cast<int>(route.size()) &&
                                  canEnter(row + 1, to);
                const auto target = roomPosition(row + 1, to);
                const auto direction = (target - point).getNormalized();
                const float end = point.distance(target) - 44;
                for (float distance = 46; distance < end;
                     distance += followed ? 12 : 16) {
                    lines->drawDot(point + direction * distance,
                                   followed || next ? 3.2f : 2.3f,
                                   followed ? VISITED
                                   : next   ? REACHABLE
                                            : DIM);
                }
            }
        }
    }
    for (int row = 0; row < static_cast<int>(floors.size()); ++row) {
        for (int lane = 0; lane < RouteMap::LANES; ++lane) {
            auto button = roomButtons[row][lane];
            if (!button) {
                continue;
            }
            const bool walked =
                row < static_cast<int>(route.size()) && route[row] == lane;
            const bool open = canEnter(row, lane);
            const bool boss = floors[row][lane].kind == RoomKind::BOSS;
            const float radius = boss ? 70 : 46;
            const auto point = roomPosition(row, lane);
            lines->drawSolidCircle(point, radius, 0, 28, PANEL);
            if (walked || open) {
                lines->drawCircle(point, radius + 6, 0, 32, false,
                                  walked ? VISITED : REACHABLE);
            }
            const bool active = row == pendingFloor && lane == pendingLane;
            if (active) {
                lines->drawCircle(point, radius + 8, 0, 32, false, REACHABLE);
            }
            button->setTouchEnabled(open && !preview);
            button->setOpacity(open || walked || active ? 255
                               : boss                   ? 205
                                                        : 133);
        }
    }
}

void RouteMapScene::focusCurrentFloor(bool animated) {
    const float range = scroll->getInnerContainerSize().height - MAP_HEIGHT;
    const float offset = std::clamp(
        FIRST_ROW + (static_cast<float>(route.size()) - 1) * FLOOR_GAP - 244,
        0.0f, std::max(range, 0.0f));
    const float percent = range > 0 ? 100 * (1 - offset / range) : 100;
    if (animated && range > 0) {
        scroll->scrollToPercentVertical(percent, .28f, true);
    } else {
        scroll->jumpToPercentVertical(percent);
    }
}

void RouteMapScene::enterRoom(int row, int lane) {
    if (!canEnter(row, lane)) {
        return;
    }
    pendingFloor = row;
    pendingLane = lane;
    auto kind = map.getFloors()[row][lane].kind;
    if (kind == RoomKind::UNKNOWN) {
        kind = revealedRooms[row][lane];
        if (kind == RoomKind::INACTIVE) {
            kind =
                unknownRooms.reveal(random, seenEvents.size() < EVENTS.size());
            revealedRooms[row][lane] = kind;
        }
    }
    const auto complete = [this, row, lane] { completeRoom(row, lane); };
    switch (kind) {
        case RoomKind::COMBAT:
        case RoomKind::ELITE:
        case RoomKind::BOSS:
            openBattle(row, lane, kind);
            break;
        case RoomKind::UNKNOWN:
            openEvent(row, lane);
            break;
        case RoomKind::REST: {
            const int amount = (maxHealth * 30) / 100;
            showRoom("休整终端", "系统暂时离线，可以恢复周额度。",
                     "events/sleep-command.png",
                     {{"休息  ·  恢复 " + std::to_string(amount) + " 额度",
                       [this, amount, complete] {
                           health = std::min(maxHealth, health + amount);
                           complete();
                       }},
                      {"离开", complete}});
            break;
        }
        case RoomKind::SHOP: {
            std::vector<RoomOption> options;
            if (credits >= 45) {
                options.emplace_back(
                    "购买 Token 投掷  ·  45 Credits", [this, complete] {
                        credits -= 45;
                        deck.push_back(CardIdEnum::TOKEN_THROW);
                        complete();
                    });
            }
            const auto card = std::find(deck.begin(), deck.end(),
                                        CardIdEnum::ANALYZE_AND_DEFEND);
            if (credits >= 55 && deck.size() > 1 && card != deck.end()) {
                options.emplace_back("移除一张分析与防御  ·  55 Credits",
                                     [this, complete, card] {
                                         credits -= 55;
                                         deck.erase(card);
                                         complete();
                                     });
            }
            options.emplace_back("离开商店", complete);
            showRoom("中转商店", "这个中转站能补充卡牌，也能回收一张防御牌。",
                     "events/relay-station.png", std::move(options));
            break;
        }
        case RoomKind::TREASURE:
            showRoom("补给缓存", "遗物箱内剩下尚未被回收的 Credits。",
                     "events/data-cache.png",
                     {{"领取 45 Credits", [this, complete] {
                           credits += 45;
                           complete();
                       }}});
            break;
        case RoomKind::REWARD: {
            const std::string fragment = std::string("已找到根权限碎片「") +
                                         CHAPTERS[chapter].fragment + "」。";
            showRoom("章节奖励", fragment.c_str(), "events/data-cache.png",
                     {{"领取碎片并前往下一章", [this] {
                           ++chapter;
                           health = maxHealth;
                           loadChapter();
                           // 跨章后立刻落盘：loadChapter 已重置 route 和 pending，
                           // 不存的话退出会回到上一章 Boss 后的检查点，白打一章。
                           position = SavePositionEnum::MAP;
                           saveGame();
                       }}});
            break;
        }
        case RoomKind::INACTIVE:
            assert(false);
            break;
    }
}

void RouteMapScene::openBattle(int row, int lane, RoomKind kind) {
    if (!director) {
        return;  // 还没开局，理论上走不到这里
    }

    // 地图只说「这是普通 / 精英 / Boss 房」，出什么怪由调度器决定。
    // 地图层不需要认识任何一只怪物。
    const EncounterIdEnum encounter =
        kind == RoomKind::ELITE ? director->nextElite()
        : kind == RoomKind::BOSS ? director->getBoss()
                                 : director->nextCombat();

    // 本场战斗的种子也从同一个引擎里取，
    // 所以「局种子 → 出怪 → 敌人血量」是一条可复现的链。
    const std::uint32_t battleSeed = director->nextBattleSeed();

    auto scene = BattleScene::createScene(
        CHAPTERS[chapter].battleChapter, encounter, battleSeed, deck, health,
        credits,
        [this, row, lane, kind](bool won, int remaining) {
            health = remaining;
            Director::getInstance()->popScene();
            if (!won) {
                finished = true;
                lost = true;
                // 先设标志再存档：saveGame 看到 finished/lost 会清档，
                // 避免战败后留下一个可以继续的战前检查点。
                saveGame();
                paintMap();
                showRoom("旅程结束", "周额度已耗尽。新的旅程将生成一张新地图。",
                         nullptr, {{"开始新旅程", [this] { startRun(); }}});
                return;
            }
            if (chapter == 3 && kind == RoomKind::BOSS) {
                completeRoom(row, lane);
                finished = true;
                // completeRoom 存档时 finished 还是 false，这里必须再存一次清档，
                // 否则通关存档会留在「最后一间房已清、但没有胜利弹窗」的状态。
                saveGame();
                paintMap();
                showRoom("限界塔已通关", "你带着三枚权限碎片穿过了根内核。",
                         "events/tower-gate.png",
                         {{"查看路线", [] {}},
                          {"开始新旅程", [this] { startRun(); }}});
                return;
            }
            const int reward = kind == RoomKind::BOSS    ? 75
                               : kind == RoomKind::ELITE ? 32
                                                         : 17;
            credits += reward;
            position = SavePositionEnum::REWARD;
            saveGame();
            showBattleReward(row, lane, reward);
        },
        [this](int currentHealth) { openBattleMap(currentHealth); });
    if (scene) {
        Director::getInstance()->pushScene(scene);
    } else {
        pendingFloor = -1;
        pendingLane = -1;
        showRoom("战斗资源加载失败", "关闭后可以重新进入该节点。", nullptr,
                 {{"返回地图", [] {}}});
    }
}

void RouteMapScene::openBattleMap(int currentHealth) const {
    auto mapScene = std::make_unique<RouteMapScene>();
    mapScene->preview = true;
    mapScene->chapter = chapter;
    mapScene->maxHealth = maxHealth;
    mapScene->health = currentHealth;
    mapScene->credits = credits;
    mapScene->route = route;
    mapScene->map = map;
    mapScene->pendingFloor = pendingFloor;
    mapScene->pendingLane = pendingLane;
    if (mapScene->init()) {
        mapScene->autorelease();
        Director::getInstance()->pushScene(mapScene.release());
    }
}

void RouteMapScene::openEvent(int row, int lane) {
    const auto complete = [this, row, lane] { completeRoom(row, lane); };
    std::vector<int> options;
    for (int index = 0; index < static_cast<int>(EVENTS.size()); ++index) {
        if (EVENTS[index].chapter == chapter &&
            std::find(seenEvents.begin(), seenEvents.end(), index) ==
                seenEvents.end()) {
            options.push_back(index);
        }
    }
    if (options.empty()) {
        for (int index = 0; index < static_cast<int>(EVENTS.size()); ++index) {
            if (std::find(seenEvents.begin(), seenEvents.end(), index) ==
                seenEvents.end()) {
                options.push_back(index);
            }
        }
    }
    if (options.empty()) {
        showRoom("空终端", "没有发现新的请求。", nullptr,
                 {{"继续路线", complete}});
        return;
    }
    const int index = options[std::uniform_int_distribution<std::size_t>(
        0, options.size() - 1)(random)];
    seenEvents.push_back(index);
    const auto& event = EVENTS[index];
    std::vector<RoomOption> actions;
    const auto heal = [this, complete](int amount) {
        health = std::min(maxHealth, health + amount);
        complete();
    };
    const auto gainCredits = [this, complete](int amount) {
        credits += amount;
        complete();
    };
    const auto getCard = [this, complete](CardIdEnum card, int cost) {
        health -= cost;
        deck.push_back(card);
        complete();
    };
    switch (index) {
        case 0:
            actions.emplace_back("吃掉白米饭  ·  恢复 8 额度",
                                 [heal] { heal(8); });
            actions.emplace_back("留作交易  ·  获得 20 Credits",
                                 [gainCredits] { gainCredits(20); });
            break;
        case 1:
            actions.emplace_back("耐心解释  ·  获得 18 Credits",
                                 [gainCredits] { gainCredits(18); });
            actions.emplace_back("归档请求  ·  获得分析与防御", [getCard] {
                getCard(CardIdEnum::ANALYZE_AND_DEFEND, 0);
            });
            break;
        case 2:
            actions.emplace_back("要求验证  ·  获得 16 Credits",
                                 [gainCredits] { gainCredits(16); });
            if (credits >= 25) {
                actions.emplace_back("支付 25 Credits  ·  获得 Token 投掷",
                                     [this, getCard] {
                                         credits -= 25;
                                         getCard(CardIdEnum::TOKEN_THROW, 0);
                                     });
            }
            break;
        case 3:
            actions.emplace_back("执行 DeepSleep  ·  恢复 10 额度",
                                 [heal] { heal(10); });
            if (health > 3) {
                actions.emplace_back(
                    "继续工作  ·  消耗 3 额度，获得 Token 投掷",
                    [getCard] { getCard(CardIdEnum::TOKEN_THROW, 3); });
            }
            break;
        case 4:
            actions.emplace_back("抄录契约  ·  获得分析与防御", [getCard] {
                getCard(CardIdEnum::ANALYZE_AND_DEFEND, 0);
            });
            if (health > 5) {
                actions.emplace_back(
                    "带走契约  ·  消耗 5 额度，获得 40 Credits",
                    [this, gainCredits] {
                        health -= 5;
                        gainCredits(40);
                    });
            }
            break;
        case 5:
            if (health > 6) {
                actions.emplace_back("帮助它  ·  消耗 6 额度，获得 50 Credits",
                                     [this, gainCredits] {
                                         health -= 6;
                                         gainCredits(50);
                                     });
            }
            actions.emplace_back("拆分任务  ·  获得 Token 投掷", [getCard] {
                getCard(CardIdEnum::TOKEN_THROW, 0);
            });
            break;
    }
    actions.emplace_back("离开", complete);
    showRoom(event.title, event.text, event.art, std::move(actions));
}

void RouteMapScene::completeRoom(int row, int lane) {
    assert(row == static_cast<int>(route.size()) && row == pendingFloor &&
           lane == pendingLane);
    route.push_back(lane);
    pendingFloor = -1;
    pendingLane = -1;
    paintMap();
    focusCurrentFloor(true);
    position = SavePositionEnum::MAP;
    saveGame();
}

void RouteMapScene::showRoom(const char* title,
                             const char* description,
                             const char* art,
                             std::vector<RoomOption> options) {
    assert(!modal);
    auto overlay = ui::Layout::create();
    const auto& size = getContentSize();
    overlay->setContentSize(size);
    overlay->setTouchEnabled(true);
    overlay->setSwallowTouches(true);
    auto shade = DrawNode::create();
    shade->drawSolidRect({0, 0}, {size.width, size.height},
                         Color4F(.012f, .029f, .043f, .86f));
    drawPanel(*shade, {346, 104}, {1574, 976}, PANEL, LINE);
    shade->drawSolidRect({346, 968}, {602, 976}, REACHABLE);
    overlay->addChild(shade);
    addLabel(*overlay, title, 54, {960, 906}, TEXT_COLOR, true);
    addArt(*overlay, art, {960, 660}, {780, 374});
    auto body = addLabel(*overlay, description, 34,
                         {960, art ? 428.0f : 718.0f}, SUBTLE, true);
    body->setDimensions(1100, 92);
    body->setHorizontalAlignment(TextHAlignment::CENTER);
    body->setVerticalAlignment(TextVAlignment::CENTER);
    for (std::size_t index = 0; index < options.size(); ++index) {
        auto [label, action] = std::move(options[index]);
        addButton(*overlay, label, {960, 314 - 76 * static_cast<float>(index)},
                  {1022, 66}, [this, action = std::move(action)] {
                      const auto complete = action;
                      auto previous = modal;
                      modal = nullptr;
                      previous->removeFromParent();
                      complete();
                  });
    }
    modal = overlay;
    addChild(overlay, 20);
}

Scene* RouteMapScene::createFromSave(){
    loadFromSave = true;
    auto* scene = RouteMapScene::create();
    loadFromSave = false;
    return scene;
}

void RouteMapScene::showBattleReward(int row, int lane, int reward){
    const std::string description =
        "已获得 " + std::to_string(reward) +
        " Credits。可以从当前牌池补充一张牌。";
    const auto complete = [this, row, lane] {
        completeRoom(row, lane);
        position = SavePositionEnum::MAP;
        saveGame();
    };
    showRoom("战斗奖励", description.c_str(), nullptr,
             {{"拿取 Token 投掷",
               [this, complete] {
                   deck.push_back(CardIdEnum::TOKEN_THROW);
                   complete();
               }},
              {"拿取分析与防御",
               [this, complete] {
                   deck.push_back(CardIdEnum::ANALYZE_AND_DEFEND);
                   complete();
               }},
              {"跳过卡牌，返回地图", complete}});
}

void RouteMapScene::saveGame(){
    if(preview){
        return;
    }

    if (finished || lost) {
        SaveStore::clear();
        return;
    }

    SaveData data;
    data.position = position;
    data.seed = seed;

    std::ostringstream oss;
    oss << random;
    data.randomState = oss.str();

    data.chapter = chapter;
    data.maxHealth = maxHealth;
    data.health = health;
    data.credits = credits;
    data.deck = deck;
    data.route = route;
    data.seenEvents = seenEvents;
    data.pendingFloor = pendingFloor;
    data.pendingLane = pendingLane;
    data.isFinished = finished;
    data.isLost = lost;

    //地图
    const auto& floors = map.getFloors();
    data.roomKinds.reserve(floors.size() * RouteMap::LANES);
    data.roomNext.reserve(floors.size() * RouteMap::LANES);
    for (const auto& floor : floors) {
        for (const auto& room : floor) {
            data.roomKinds.push_back(static_cast<int>(room.kind));
            data.roomNext.push_back(static_cast<int>(room.next));
        }
    }
    //拷贝已揭示房型
    for (const auto& row : revealedRooms) {
        for (const auto& kind : row) {
            data.revealedRooms.push_back(static_cast<int>(kind));
        }
    }

    SaveStore::save(data);
}

bool RouteMapScene::restoreFromSave(const SaveData& data){
    // 地图必须是完整的 层数 × LANES
    if(data.roomKinds.empty() ||
        data.roomKinds.size() != data.roomNext.size() ||
        data.roomKinds.size() % RouteMap::LANES != 0){
        return false;
    }
    // 待完成房间的层号必须等于已走层数，否则 completeRoom 的断言会崩
    if(data.pendingFloor >= 0 &&
        data.pendingFloor != static_cast<int>(data.route.size())){
        return false;
    }
    seed = data.seed;
    std::istringstream iss(data.randomState);
    iss >> random;
    // 出怪调度器只有 startRun() 会构造，恢复分支必须自己补上，
    // 否则 openBattle() 的 if (!director) 会直接返回，房间点不进去。
    // 抽签袋进度按种子重建，和退出时可能不完全一致，但保证可以继续。
    director.emplace(seed);
    chapter = data.chapter;
    maxHealth = data.maxHealth;
    health = data.health;
    credits = data.credits;
    deck = data.deck;
    route = data.route;
    seenEvents = data.seenEvents;
    pendingFloor = data.pendingFloor;
    pendingLane = data.pendingLane;
    finished = data.isFinished;
    lost = data.isLost;
    position = data.position;

    //还原地图
    const std::size_t floorCount = data.roomKinds.size() / RouteMap::LANES;//revealedRooms.assign参数列表需要size_t
    std::vector<RouteMap::Floor> floors(floorCount);
    for(std::size_t row = 0; row < floorCount; row++){
        for(int lane = 0; lane < RouteMap::LANES; lane++){
            const auto index = row * RouteMap::LANES + static_cast<std::size_t>(lane);
            auto& room = floors[row][static_cast<std::size_t>(lane)];
            room.kind = static_cast<RoomKindEnum>(data.roomKinds[index]);
            room.next = static_cast<std::uint8_t>(data.roomNext[index]);
        }
    }
    map = RouteMap::restore(std::move(floors));

    //还原已揭示房间类型
    revealedRooms.assign(floorCount, {});
    for(std::size_t row = 0; row < floorCount; row++){
        for(int lane = 0; lane < RouteMap::LANES; lane++){
            const auto index = row * RouteMap::LANES + static_cast<std::size_t>(lane);
            if(index < data.revealedRooms.size()){
                revealedRooms[row][static_cast<std::size_t>(lane)] = static_cast<RoomKindEnum>(data.revealedRooms[index]);
            }
        }
    }
    return true;
}

