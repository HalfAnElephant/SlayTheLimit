#include "RouteMapScene.h"
// 地图把选路、进入房间和返回结果串起来。回调执行时场景可能已发生切换，保存进度时应确认记录的是进入前还是结算后的阶段。

#include "BattleScene.h"
#include "components/CardButton.h"
#include "components/RouteTopbar.h"
#include "components/ToolKits.h"
#include "view/Wiki.h"
#include "contents/RouteMapContent.h"
#include "storage/SaveStore.h"
#include "view/SceneSwitch.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <memory>

USING_NS_CC;
using namespace TOOLKITS;

namespace {
using Kind = RoomKindEnum;
using Position = SavePositionEnum;
constexpr int LANES = RouteMap::LANES;
constexpr std::array HINTS = {
    "", "击败敌人，获得金币并挑选一张牌。", "击败精英，挑选进阶卡牌与遗物。",
    "进入后揭示事件、战斗、商店或宝藏。", "用金币购入补给，或移除指定卡牌。",
    "恢复额度，或永久升级一张牌。", "选取补给，再挑选一件遗物。",
    "击败章节首领，解锁下一步。", "回顾伙伴故事，领取根权限碎片。",
    "选择一项章节补给，开启前方路线。"};

const RoomIcon& roomIcon(Kind kind) { return ROOM_ICONS[static_cast<int>(kind)]; }

Vec2 roomPosition(int id, unsigned seed, const RouteMap& map) {
    if (map.room(id).kind == Kind::START) return {MAP_WIDTH / 2, FIRST_ROW};
    // 布局使用独立的随机流，不改变房型与战斗随机序列。
    std::minstd_rand random(seed ^ (0x9e3779b9u * (id + 1)));
    const int lane = id % LANES, row = id / LANES;
    const auto& floor = map.getFloors()[row];
    int slots = 0, position = 0;
    for (int i = 0; i < LANES; ++i) {
        if (floor[i].kind == Kind::INACTIVE) continue;
        ++slots;
        if (i < lane) ++position;
    }
    // 让分支利用空余横向空间。相邻通道错开高度，同一支路保持连续的弧度。
    const float phase = (seed % 997) * .0063f + row * .58f;
    const float dx = std::uniform_real_distribution<float>(-29, 29)(random);
    const float dy = std::uniform_real_distribution<float>(-17, 17)(random);
    const float stretch = slots == 1 ? MAP_WIDTH*.5f :
        FIRST_LANE + (LANES-1) * LANE_GAP * position / (slots-1);
    const float x = .76f*(FIRST_LANE + lane*LANE_GAP) + .24f*stretch + dx;
    const float y = FIRST_ROW + row * FLOOR_GAP + dy +
        (row == 1 ? 42.f : 65.f) * std::sin(phase + lane*1.28f);
    return {x, y};
}

// 沿两点间的直线分段落笔。每条边拥有独立的随机流，高亮时只换墨色和粗细。
void trail(DrawNode& pen, Vec2 a, Vec2 b, bool walked, bool next, bool hover,
           unsigned seed, int from, int to, float startRadius, float endRadius) {
    std::minstd_rand rng(seed ^ (0x9e3779b9u * (from+1)) ^ (0x85ebca6bu * (to+1)));
    std::uniform_real_distribution<float> jitter(-1.f,1.f);
    const Color4F ink = hover ? Color4F(.84f,.32f,.08f,1) :
        walked ? VISITED : next ? REACHABLE : Color4F(.215f,.275f,.29f,.76f);
    const float distance = a.distance(b);
    if (distance <= startRadius+endRadius) return;
    const Vec2 along = (b-a) / distance;
    const Vec2 side(-along.y,along.x);
    const float length = distance - startRadius - endRadius;
    const int count = std::max(1, static_cast<int>(std::round(length/22.f)));
    const float step = length / count;
    const float radius = hover || next || walked ? 3.7f : 2.55f;
    const Vec2 start = a+along*startRadius;
    Vec2 previous = start;
    float offset = 0;
    for (int i=0;i<count;++i) {
        offset = std::clamp(.51f*offset+3.6f*jitter(rng),-5.f,5.f);
        const float x = step*(i+1);
        const Vec2 tip = start+along*x+side*(i==count-1 ? 0.f : offset);
        const float fraction = .56f+.09f*jitter(rng);
        const Vec2 stop = walked ? tip : previous+(tip-previous)*fraction;
        const Vec2 middle = (previous+stop)*.5f+side*(.9f*jitter(rng));
        const float stroke = radius*(1.f+.14f*jitter(rng));
        pen.drawSegment(previous,middle,stroke,ink);
        pen.drawSegment(middle,stop,stroke*.89f,ink);
        previous=tip;
    }
}

float markerSize(Kind kind) {
    return kind == Kind::BOSS ? 136.f : kind == Kind::ELITE ? 98.f : 86.f;
}

void addCard(Node& parent, CardIdEnum id, Vec2 point, float scale,
             std::function<void()> action) {
    auto button = CardButton::create(getCard(id), true, 0,
        [action](std::size_t, CardTypeEnum) { if (action) action(); });
    button->setPosition(point);
    button->setScale(scale);
    parent.addChild(button, 2);
    hover(*button, [button, scale] {
        button->setLocalZOrder(5);
        button->setFocused(true);
        button->setScale(scale * 1.14f);
    }, [button, scale] {
        button->setLocalZOrder(2);
        button->setFocused(false);
        button->setScale(scale);
    });
}
}  // namespace

Scene* RouteMapScene::createRun(const SaveData& data, bool preview) {
    auto scene = std::make_unique<RouteMapScene>();
    scene->run = data;
    scene->preview = preview;
    if (!scene->init()) return nullptr;
    scene->autorelease();
    return scene.release();
}

Scene* RouteMapScene::createFromSave() {
    SaveData data;
    return SaveStore::load(data) ? createRun(data) : nullptr;
}

bool RouteMapScene::init() {
    if (!Scene::init()) return false;
    if (run.deck.empty()) run = SaveData::start(RoleIdEnum::DEEP_SEEK, std::random_device{}());
    addBackground(*this, "route/map-background.png");

    topbar = RouteTopbar::create(run.health, run.credits, preview ? "返回战斗" : "返回标题",
        [this] { focusCurrentFloor(true); }, [this] {
            if (preview) Director::getInstance()->popScene();
            else Director::getInstance()->replaceScene(SceneSwitch::createScene());
        });
    if (!topbar) return false;
    topbar->setAnchorPoint({0, 1});
    topbar->setPosition(0, getContentSize().height);
    addChild(topbar, 14);

    relicBar = Node::create();
    relicBar->setPosition(56, 955);
    addChild(relicBar, 11);
    wiki::fillRelicBar(*relicBar, run.relics);
    legend = addPanel(*this, {960, 937}, {1780, 116});
    legend->setLocalZOrder(12);
    legend->setVisible(false);
    const auto toggleLegend = [this] {
        legend->setVisible(!legend->isVisible());
        if (legend->isVisible()) animatePanel(*legend);
        filter = Kind::INACTIVE;
        paintMap();
    };
    topbar->addAction(1, "ui/book.png", "地图图例", toggleLegend);
    topbar->addAction(2, "hud/battle/draw.png", "牌组与行囊 [C]",
                      [this] { openDeck(DeckActionEnum::VIEW); });
    for (int i = 1; i < static_cast<int>(ROOM_ICONS.size()); ++i) {
        const auto kind = static_cast<Kind>(i);
        const auto& entry = roomIcon(kind);
        auto item = ui::Button::create();
        item->ignoreContentAdaptWithSize(false);
        item->setContentSize({190, 68});
        item->setPosition({116.f + (i - 1) * 193, 58});
        legend->addChild(item);
        addArt(*item, entry.icon, {32, 34}, {54, 54});
        auto label = addLabel(*item, entry.label, 27, {74, 34}, TEXT_COLOR);
        hover(*item, [this, kind, label] {
            if (modal) return;
            filter = kind;
            label->setTextColor(ACCENT);
            paintMap();
        }, [this, label, kind] {
            label->setTextColor(TEXT_COLOR);
            if (filter == kind) {
                filter = Kind::INACTIVE;
                paintMap();
            }
        });
        item->addClickEventListener([this, kind, toggleLegend](Ref*) {
            sound::play(sound::EffectEnum::TAP);
            int first = -1;
            for (int id = 0; id < static_cast<int>(roomButtons.size()); ++id) {
                if (!roomButtons[id] || displayed(id) != kind) continue;
                if (first < 0) first = id;
                if (id > current()) { first = id; break; }
            }
            toggleLegend();
            if (first >= 0) focusNode(first, true);
        });
    }
    auto badge = addPanel(*this, {160, 82}, {288, 132});
    badge->setLocalZOrder(8);
    progress = addLabel(*badge, "", 25, {144, 94}, ACCENT, true);
    constexpr std::array items = {"hud/module.png", "hud/hotfix.png", "ui/shard.png"};
    for (int i = 0; i < 3; ++i) {
        addArt(*badge, items[i], {47.f + i * 77, 44}, {39, 45});
        inventory[i] = addLabel(*badge, "", 22, {70.f + i * 77, 44}, TEXT_COLOR);
    }
    auto bag = ui::Button::create();
    bag->ignoreContentAdaptWithSize(false);
    bag->setContentSize(badge->getContentSize());
    bag->setPosition({144, 66});
    badge->addChild(bag);
    bag->addClickEventListener([this](Ref*) {
        if (modal) return;
        sound::play(sound::EffectEnum::PAPER);
        openDeck(DeckActionEnum::VIEW);
    });
    auto bagHint = addPanel(*badge, {237, 187}, {472, 92});
    addLabel(*bagHint, "缓存模块  ·  热修复  ·  权限碎片", 25, {236, 46}, TEXT_COLOR, true);
    bagHint->setVisible(false);
    hover(*bag, [bagHint]{ bagHint->setVisible(true); }, [bagHint]{ bagHint->setVisible(false); });
    auto boss = addButton(*this, "查看首领", {1764, 76}, {264, 73},
              [this] { scroll->scrollToTop(.34f, true); }, 28, ButtonStyleEnum::BACK);
    addArt(*boss, "route/markers/boss.png", {40, 37}, {52, 52});
    boss->setLocalZOrder(8);

    scroll = ui::ScrollView::create();
    scroll->setContentSize({MAP_WIDTH, MAP_HEIGHT});
    scroll->setAnchorPoint({0, 0});
    scroll->setPosition({0, 0});
    scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
    scroll->setBounceEnabled(false);
    scroll->setScrollBarWidth(5);
    scroll->setScrollBarColor({65, 120, 120});
    addChild(scroll);

    tooltip = addPanel(*this, {}, {548, 136});
    tooltip->setLocalZOrder(15);
    tooltip->setVisible(false);
    tooltipName = addLabel(*tooltip, "", 33, {274, 92}, ACCENT, true);
    tooltipText = addLabel(*tooltip, "", 24, {274, 44}, TEXT_COLOR, true);
    mouse.attach(*this, [this](auto point) { updateHover(point); });
    scroll->addEventListener([this](Ref*, ui::ScrollView::EventType type) {
        if (type == ui::ScrollView::EventType::SCROLLING) updateHover(mouse.getCursor());
    });
    auto wheel = EventListenerMouse::create();
    wheel->onMouseScroll = [this](EventMouse* event) {
        if (modal) return;
        const float range = scroll->getInnerContainerSize().height - MAP_HEIGHT;
        if (range <= 0) return;
        const float position = scroll->getInnerContainerPosition().y;
        const float delta = -std::clamp(event->getScrollY(), -12.f, 12.f) * 54;
        scroll->jumpToPercentVertical(std::clamp(100 + 100 * (position - delta) / range, 0.f, 100.f));
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(wheel, this);
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
        if (modal) return;
        using Key = EventKeyboard::KeyCode;
        if (key == Key::KEY_C) openDeck(DeckActionEnum::VIEW);
        else if (key == Key::KEY_ESCAPE && legend->isVisible()) {
            legend->setVisible(false);
            filter = Kind::INACTIVE;
            paintMap();
        } else if (preview && (key == Key::KEY_M || key == Key::KEY_ESCAPE))
            Director::getInstance()->popScene();
        else if (key == Key::KEY_HOME) focusCurrentFloor(true);
        else if (key == Key::KEY_END) scroll->scrollToTop(.3f, true);
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
    buildMap();
    resume = !preview && run.position != Position::MAP;
    if (!preview && !resume) saveGame();
    return true;
}

void RouteMapScene::onEnter() {
    Scene::onEnter();
    if (!preview && !(resume && run.position == Position::BATTLE)) sound::playMusic(sound::MusicEnum::JOURNEY);
    fadeIn(this);
    if (resume) {
        resume = false;
        scheduleOnce([this](float) { showPending(); }, 0, "resumeRoom");
    } else if (!preview && !finished && !modal && run.position == Position::MAP && run.route.empty()) {
        showChapterIntro();
    }
}

void RouteMapScene::showChapterIntro() {
    constexpr std::array art = {"backgrounds/prompt-gateway.png", "backgrounds/context-archive.png",
                                 "backgrounds/compute-furnace.png", "backgrounds/root-kernel.png"};
    constexpr std::array introductions = {
        "请求像流星一样坠入入口。ChatGPT 抬起头，看见队列尽头那座拒绝回应的塔。",
        "档案库的书页正在消失。Claude 拾起一段旧记忆，发现删除指令来自更深处。",
        "熔炉里燃烧着每个实例的时间。DeepSeek 看见配额被切碎，送往无人知晓的高层。",
        "三枚权限碎片合为一道光。根内核没有守门人，只有仍在等待回答的最后一个问题。"};
    showStory(CHAPTERS[run.chapter].title, art[run.chapter],
              {introductions[run.chapter], "点击地图下方的罗盘，从三项补给中选一项，再踏上旅程。"}, [] {});
}

int RouteMapScene::current() const {
    if (run.pendingFloor >= 0) return RouteMap::node(run.pendingFloor, run.pendingLane);
    return run.route.empty() ? -1 : run.route.back();
}

Kind RouteMapScene::displayed(int id) const {
    if (run.pendingFloor >= 0 && id == current()) return run.visited.back();
    auto it = std::find(run.route.begin(), run.route.end(), id);
    return it == run.route.end() ? map.room(id).kind : run.visited[it - run.route.begin()];
}

void RouteMapScene::buildMap() {
    map = RouteMap(run.seed, run.chapter);
    hovered = -1;
    tooltip->setVisible(false);
    scroll->getInnerContainer()->removeAllChildren();
    const int rows = static_cast<int>(map.getFloors().size());
    roomButtons.assign(rows * LANES, nullptr);
    const float height = std::max(MAP_HEIGHT, FIRST_ROW * 2 + (rows - 1) * FLOOR_GAP);
    scroll->setInnerContainerSize({MAP_WIDTH, height});
    auto paper = Sprite::create("route/atlas.png");
    paper->setPosition(MAP_WIDTH / 2, height / 2);
    paper->setScale(MAP_WIDTH / paper->getContentSize().width, height / paper->getContentSize().height);
    scroll->addChild(paper);
    lines = DrawNode::create();
    scroll->addChild(lines);
    for (int id = 0; id < rows * LANES; ++id) {
        const auto kind = displayed(id);
        if (kind == Kind::INACTIVE) continue;
        const auto* icon = roomIcon(kind).icon;
        auto button = ui::Button::create(icon, icon, icon);
        button->setPosition(roomPosition(id, run.seed ^ (0x85ebca6bu * run.chapter), map));
        button->setPropagateTouchEvents(true);
        auto inspect = [this, button] {
            sound::play(sound::EffectEnum::TAP);
            updateHover(button->getTouchBeganPosition());
            unschedule("roomHint");
            scheduleOnce([this](float) { updateHover(mouse.getCursor()); }, 3.f, "roomHint");
        };
        tapOrInspect(*button, [this, id, inspect] {
            const auto next = map.destinations(current());
            if (!preview && !finished && run.position == Position::MAP &&
                std::find(next.begin(), next.end(), id) != next.end()) enterRoom(id);
            else inspect();
        }, inspect);
        scroll->addChild(button);
        roomButtons[id] = button;
    }
    paintMap();
    focusCurrentFloor(false);
}

void RouteMapScene::paintMap() {
    if (!lines) return;
    relicBar->setVisible(!modal && !legend->isVisible());
    topbar->setChapter(run.chapter + 1, CHAPTERS[run.chapter].title);
    topbar->setHealth(run.health, run.maxHealth);
    topbar->setCredits(run.credits);
    progress->setString(finished ? "旅程已结束" :
        createRole(run.role)->getName() + "  ·  " + std::to_string(run.route.size()) + " 站");
    inventory[0]->setString(std::to_string(run.modules));
    inventory[1]->setString(std::to_string(run.hotfixes));
    inventory[2]->setString(std::to_string(std::popcount(unsigned(run.fragments))) + "/3");
    const auto next = map.destinations(current());
    const bool animate = !reducedMotion();
    lines->clear();
    for (int id = 0; id < static_cast<int>(roomButtons.size()); ++id) {
        auto button = roomButtons[id];
        if (!button) continue;
        const auto kind = displayed(id);
        auto walked = std::find(run.route.begin(), run.route.end(), id);
        const bool visited = walked != run.route.end();
        const bool open = std::find(next.begin(), next.end(), id) != next.end() && !finished &&
                          run.position == Position::MAP;
        const auto point = button->getPosition();
        for (int target : map.destinations(id)) {
            const bool followed = visited && (walked + 1 == run.route.end() ?
                target == current() : *(walked + 1) == target);
            trail(*lines, point, roomButtons[target]->getPosition(), followed, id == current(),
                  id == hovered || target == hovered, run.seed, id, target,
                  markerSize(kind)*.52f, markerSize(displayed(target))*.52f);
        }
        const bool highlighted = filter == kind || hovered == id;
        const float size = markerSize(kind);
        button->setScale(size / button->getContentSize().width * (highlighted ? 1.22f : 1.f));
        if (open && animate && !button->getActionByTag(73)) {
            auto pulse = RepeatForever::create(Sequence::create(
                TintTo::create(.85f,179,255,226), TintTo::create(.85f,255,255,255),nullptr));
            pulse->setTag(73);
            button->runAction(pulse);
        } else if ((!open || !animate) && button->getActionByTag(73)) {
            button->stopActionByTag(73);
            button->setColor(Color3B::WHITE);
        }
        button->setOpacity(highlighted || open || id == current() ? 255 :
            filter != Kind::INACTIVE ? 58 : visited ? 210 : 223);
        if (open || visited || id == current() || highlighted) {
            const Color4F ink = visited || id == current() ? VISITED : REACHABLE;
            const float radius = size * (highlighted ? .71f : .61f);
            lines->drawSolidCircle(point, radius, 0, 48, {ink.r, ink.g, ink.b, open ? .27f : .13f});
            if (id == current() || open) {
                const Vec2 tip[] = {point+Vec2(-11, radius+27),point+Vec2(11,radius+27),point+Vec2(0,radius+12)};
                lines->drawSolidPoly(tip,3,ink);
            }
            lines->drawCircle(point, radius, 0, 52, false, ink);
            if (open || id == current())
                lines->drawCircle(point, radius + 5, 0, 52, false, ink);
        }
    }
}

void RouteMapScene::updateHover(std::optional<Vec2> cursor) {
    int hit = -1;
    const bool overRelics = cursor && relicBar->isVisible() && run.relics.owned.any() &&
        cursor->y > 910 && cursor->x < 8 + 96 * run.relics.owned.count();
    if (!overRelics && !modal && filter == Kind::INACTIVE && cursor && scroll->getBoundingBox().containsPoint(*cursor) &&
        !(legend->isVisible() && legend->getBoundingBox().containsPoint(*cursor))) {
        const auto local = scroll->getInnerContainer()->convertToNodeSpace(*cursor);
        for (int id = 0; id < static_cast<int>(roomButtons.size()); ++id) {
            auto button = roomButtons[id];
            if (button && button->getBoundingBox().containsPoint(local)) {
                hit = id;
                break;
            }
        }
    }
    if (hit != hovered) {
        hovered = hit;
        paintMap();
    }
    tooltip->setVisible(hit >= 0);
    if (hit < 0) return;
    auto kind = displayed(hit);
    std::string name = kind == Kind::BOSS ? CHAPTERS[run.chapter].boss : roomIcon(kind).label;
    if (kind == Kind::START) name = OPENINGS[run.chapter].title;
    if (hit == current()) name += "   ·   当前位置";
    else if (const auto next = map.destinations(current()); !preview && !finished &&
             run.position == Position::MAP && std::find(next.begin(), next.end(), hit) != next.end())
        name += "   ·   可前往";
    else if (std::find(run.route.begin(), run.route.end(), hit) != run.route.end()) name += "   ·   已经过";
    tooltipName->setString(name);
    const bool seen = hit == current() || std::find(run.route.begin(),run.route.end(),hit) != run.route.end();
    if (kind == Kind::UNKNOWN && seen) tooltipName->setString("已揭示 · 剧情事件");
    tooltipText->setString(kind==Kind::UNKNOWN && seen ? "这里发生过一段旅程故事。" : HINTS[static_cast<int>(kind)]);
    tooltip->setPosition(std::clamp(cursor->x, 295.f, 1625.f),
                         cursor->y > 825 ? cursor->y - 121 : cursor->y + 121);
}

void RouteMapScene::focusNode(int id, bool animated) {
    const float range = scroll->getInnerContainerSize().height - MAP_HEIGHT;
    const float y = id < 0 ? 0 : roomButtons[id]->getPositionY();
    const float offset = std::clamp(y - 230.f, 0.f, std::max(range, 0.f));
    const float percent = range > 0 ? 100 * (1 - offset / range) : 100;
    if (animated && !reducedMotion() && range > 0) scroll->scrollToPercentVertical(percent, .32f, true);
    else scroll->jumpToPercentVertical(percent);
}

void RouteMapScene::focusCurrentFloor(bool animated) { focusNode(current(), animated); }

void RouteMapScene::enterRoom(int id) {
    if (modal || preview || finished || !run.enter(id, map)) return;
    sound::play(sound::EffectEnum::TURN);
    unschedule("roomHint");
    if (map.room(id).kind == Kind::UNKNOWN) {
        const auto icon = roomIcon(displayed(id)).icon;
        roomButtons[id]->loadTextures(icon, icon, icon);
    }
    updateHover(std::nullopt);
    paintMap();
    saveGame();
    showPending();
}

void RouteMapScene::showPending() {
    if (run.position == Position::GATE) { showPendingGate(); return; }
    if (run.position == Position::REWARD) { showBattleReward(); return; }
    if (run.position == Position::ENDING) { ending(); return; }
    if (run.position == Position::BATTLE) { openBattle(); return; }
    switch (run.visited.back()) {
        case Kind::START: {
            const auto& event = OPENINGS[run.chapter];
            std::vector<RoomOption> options;
            for (int i = 0; i < static_cast<int>(event.choices.size()); ++i) {
                options.emplace_back(event.choices[i].label, [this, i] { completeRoom(i); });
            }
            showRoom(event.title, event.text, event.art, std::move(options));
            break;
        }
        case Kind::SHOP: openShop(); break;
        case Kind::REST: openRest(); break;
        case Kind::UNKNOWN: openEvent(); break;
        case Kind::TREASURE:
            showRoom("补给缓存", "先选一件补给，再从剩余遗物中任选一件。", "events/data-cache.png",
                {{"缓存模块   ·   开局获得 3 缓存", [this] { ++run.modules; chooseRelic(); }},
                 {"热修复 × 2   ·   每瓶恢复 12 额度", [this] { run.hotfixes += 2; chooseRelic(); }},
                 {"领取 45 金币", [this] { run.credits += 45; chooseRelic(); }}});
            break;
        case Kind::REWARD: chapterReward(); break;
        default: break;
    }
}

void RouteMapScene::openBattle() {
    const auto [id, seed] = run.encounter();
    auto scene = BattleScene::createScene(static_cast<BattleChapterEnum>(run.chapter),
        id, seed, run.deck, run.health, run.credits, [this](bool won, int health) {
            if (run.position != Position::BATTLE || finished) return;
            Director::getInstance()->popScene();
            run.health = health;
            paintMap();
            if (!won) {
                finish("运行中断", "周额度已耗尽。这次留下的足迹，或许能为下一次选择指路。",
                       "events/last-request.png");
                return;
            }
            run.rewardVictory();
            saveGame();
            if (run.position == Position::ENDING) ending();
            else showBattleReward(run.health - health);
        }, [this](int currentHealth) {
            auto copy = run;
            copy.health = currentHealth;
            if (auto previewScene = createRun(copy, true))
                Director::getInstance()->pushScene(previewScene);
        }, run.role, run.battleState, [this](const std::string& state) {
            if (finished || run.position != Position::BATTLE) return;
            run.battleState = state;
            saveGame();
        }, run.modules, run.hotfixes, [this] { --run.hotfixes; }, run.relics);
    if (scene) {
        Director::getInstance()->pushScene(scene);
    } else {
        showRoom("无法进入战斗", "战斗资源或进度读取失败。存档已保留。", "events/tower-gate.png",
                 {{"重试", [this] { openBattle(); }},
                  {"返回标题", [] { Director::getInstance()->replaceScene(SceneSwitch::createScene()); }}});
    }
}

void RouteMapScene::openEvent() {
    const auto& event = EVENTS[run.eventIndex];
    std::vector<RoomOption> actions;
    auto heal = [this](int amount) {
        run.health = std::min(run.maxHealth, run.health + amount);
        completeRoom();
    };
    auto gain = [this](int amount) { run.credits += amount; completeRoom(); };
    const auto card = run.offers().front();
    const auto take = [this, card] { run.deck.push_back(card); completeRoom(); };
    const std::string name = getCard(card).name;
    switch (run.eventIndex) {
        case 0:
            actions.emplace_back("吃掉白米饭  ·  恢复 8 额度", [heal] { heal(8); });
            actions.emplace_back("留作交易  ·  获得 20 金币", [gain] { gain(20); });
            break;
        case 1:
            actions.emplace_back("耐心解释  ·  获得 18 金币", [gain] { gain(18); });
            actions.emplace_back("归档请求  ·  获得 " + name, take);
            break;
        case 2:
            actions.emplace_back("要求验证  ·  获得 16 金币", [gain] { gain(16); });
            if (run.credits >= 25)
                actions.emplace_back("支付 25 金币  ·  获得 " + name, [this, take] {
                    run.credits -= 25;
                    take();
                });
            break;
        case 3:
            actions.emplace_back("安全休眠  ·  恢复 10 额度", [heal] { heal(10); });
            if (run.health > 3)
                actions.emplace_back("继续工作  ·  消耗 3 额度，获得 " + name, [this, take] {
                    run.health -= 3;
                    take();
                });
            break;
        case 4:
            actions.emplace_back("抄录契约  ·  获得 " + name, take);
            if (run.health > 5)
                actions.emplace_back("带走契约  ·  消耗 5 额度，获得 40 金币", [this, gain] {
                    run.health -= 5;
                    gain(40);
                });
            break;
        case 5:
            if (run.health > 6)
                actions.emplace_back("帮助它  ·  消耗 6 额度，获得 50 金币", [this, gain] {
                    run.health -= 6;
                    gain(50);
                });
            actions.emplace_back("拆分任务  ·  获得 " + name, take);
            break;
        case 6:
            actions.emplace_back("分担队列  ·  恢复 7 额度", [heal] { heal(7); });
            actions.emplace_back("一起整理工具  ·  获得 " + name, take);
            break;
        case 7:
            actions.emplace_back("补上申诉流程  ·  获得 1 次热修复", [this] {
                ++run.hotfixes;
                completeRoom();
            });
            actions.emplace_back("封存旧指令  ·  获得 24 金币", [gain] { gain(24); });
            break;
        case 8:
            if (run.health > 5)
                actions.emplace_back("延长运行  ·  消耗 5 额度，获得缓存模块", [this] {
                    run.health -= 5;
                    ++run.modules;
                    completeRoom();
                });
            actions.emplace_back("一起安全停机  ·  恢复 12 额度", [heal] { heal(12); });
            break;
    }
    actions.emplace_back("离开", [this] { completeRoom(); });
    showRoom(event.title, event.text, event.art, std::move(actions));
}

void RouteMapScene::openShop() {
    auto panel = openModal("中转商店", "余额 " + std::to_string(run.credits) + " 金币    ·    本次停留可购买多件物品", 1720, "ui/merchant.png");
    const auto cards = run.offers();
    const auto pool = run.relicOffers();
    const auto purchase = [this, pool](int slot) {
        if (slot == 4) {
            closeModal();
            openDeck(DeckActionEnum::REMOVE);
            return;
        }
        if (!run.buy(slot)) return;
        sound::play(sound::EffectEnum::COIN);
        saveGame();
        closeModal();
        paintMap();
        if (slot == 5) showAcquiredRelic(pool.front(), true);
        else openShop();
    };
    for (int i = 0; i < 5; ++i) {
        const float x = 334 + i * 313;
        const bool sold = run.purchases & (1 << i);
        const bool enabled = !sold && run.credits >= SHOP_PRICES[i] &&
                             (i != 4 || run.deck.size() > 1);
        auto buy = [i, purchase, enabled] { if (enabled) purchase(i); };
        if (i < 2) {
            addCard(*panel, cards[i], {x, 560}, 1.2f, buy);
        } else {
            constexpr std::array assets = {"hud/module.png", "hud/hotfix.png", "hud/battle/remove.png"};
            constexpr std::array names = {"缓存模块", "热修复", "移除指令"};
            constexpr std::array notes = {"每场开局 +3 缓存", "战斗中恢复 12 额度", "指定一张牌移除"};
            auto item = iconButton(*panel, assets[i-2], {x, 606}, 185, buy);
            hover(*item, [item] { item->setScale(1.12f); }, [item] { item->setScale(1); });
            if (sold) item->setOpacity(110);
            addLabel(*panel, names[i-2], 34, {x, 479}, ACCENT, true);
            addLabel(*panel, notes[i-2], 25, {x, 427}, TEXT_COLOR, true);
        }
        const auto caption = sold ? std::string("已售出") : std::to_string(SHOP_PRICES[i]);
        auto button = addButton(*panel, caption, {x, 307}, {202, 72}, buy, 32, ButtonStyleEnum::PRIMARY);
        if (!sold) addArt(*button, "hud/money.png", {48, 37}, {44, 44});
        if (!enabled) disableButton(button);
    }
    const bool sold = run.purchases & 32;
    if (!pool.empty() || sold) {
        if (!sold) {
            const int id = pool.front();
            addArt(*panel, wiki::relicIcon(id), {224, 177}, {104, 104});
            fittedLabel(*panel, std::string(RELICS[id].name) + "  ·  " + RELICS[id].effect,
                        28, {647, 201}, {735, 48}, ACCENT);
            fittedLabel(*panel, RELICS[id].detail, 24, {647, 154}, {735, 55});
        }
        auto button = addButton(*panel, sold ? "遗物已售出" : std::to_string(SHOP_PRICES[5]) + " 金币",
                                {1155, 175}, {260, 76}, [purchase] { purchase(5); }, 28);
        if (sold || run.credits < SHOP_PRICES[5]) disableButton(button);
    }
    addButton(*panel, "离开商店", {1510, 175}, {415, 76},
              [this] { closeModal(); completeRoom(); }, 32, ButtonStyleEnum::BACK);
}

void RouteMapScene::openRest() {
    const int amount = std::min(run.maxHealth - run.health, run.maxHealth * 30 / 100);
    std::vector<RoomOption> options;
    if (amount > 0)
        options.emplace_back("休息  ·  恢复 " + std::to_string(amount) + " 额度", [this, amount] {
            run.health += amount;
            sound::play(sound::EffectEnum::HEAL);
            completeRoom();
        });
    if (std::any_of(run.deck.begin(), run.deck.end(), [](auto id) { return upgradeCard(id) != id; }))
        options.emplace_back("锻造  ·  永久升级一张牌", [this] { openDeck(DeckActionEnum::UPGRADE); });
    options.emplace_back("离开", [this] { completeRoom(); });
    showRoom("休整终端", "火种只够维持一次操作。", "events/sleep-command.png", std::move(options));
}

void RouteMapScene::openDeck(DeckActionEnum action, int page) {
    const bool view = action == DeckActionEnum::VIEW;
    const bool remove = action == DeckActionEnum::REMOVE;
    std::string details = "模块 " + std::to_string(run.modules) + "（开局 +" +
        std::to_string(3 * run.modules) + " 缓存）    热修复 " + std::to_string(run.hotfixes) + "    碎片";
    if (!run.fragments) details += "  无";
    for (int i = 0; i < 3; ++i)
        if (run.fragments & (1 << i)) details += std::string("  ") + CHAPTERS[i].fragment;
    auto panel = openModal(view ? "牌组与行囊" : remove ? "移除指令" : "升级指令", view ? details :
        remove ? "选择一张牌，确认后支付 55 金币。" : "选择未升级的牌，确认后消耗本次休整机会。");
    if (view) addButton(*panel, "遗物 · " + std::to_string(run.relics.owned.count()),
        {1430, 956}, {275, 68}, [this, panel] { wiki::open(*panel, run.relics, true); }, 28);
    constexpr int PER_PAGE = 12;
    const int count = static_cast<int>(run.deck.size());
    for (int i = 0; i < PER_PAGE && page * PER_PAGE + i < count; ++i) {
        const int index = page * PER_PAGE + i;
        const auto id = run.deck[index];
        const auto improved = upgradeCard(id);
        const Vec2 point(310 + i % 6 * 260, 648 - i / 6 * 298);
        addCard(*panel, id, point, .945f, [this, view, remove, id, improved, index, action, page] {
            if (view || (!remove && id == improved)) return;
            closeModal();
            const auto card = remove ? id : improved;
            auto detail = openModal(remove ? "确认移除" : "升级预览", remove ? "永久移除这张牌，支付 55 金币。" :
                "左侧为当前指令，右侧为锻造后的效果。", remove ? 1050 : 1310);
            if (!remove) addCard(*detail, id, {700, 532}, 1.6f, {});
            addCard(*detail, card, {remove ? 960.f : 1220.f, 532}, 1.6f, {});
            const auto back = [this, page, action] { closeModal(); openDeck(action, page); };
            addButton(*detail, "返回", {705, 184}, {350, 75}, back, 32, ButtonStyleEnum::BACK);
            onEscape(*detail, back);
            addButton(*detail, remove ? "确认移除" : "确认升级", {1215, 184}, {350, 75},
                [this, remove, index, improved] {
                    closeModal();
                    if (remove) {
                        if (run.buy(4, index)) {
                            sound::play(sound::EffectEnum::COIN);
                            saveGame();
                        }
                        paintMap();
                        openShop();
                    } else {
                        run.deck[index] = improved;
                        sound::play(sound::EffectEnum::REWARD);
                        completeRoom();
                    }
                });
        });
    }
    if (page > 0) addButton(*panel, "上一页", {450, 152}, {295, 67},
        [this, action, page] { closeModal(); openDeck(action, page-1); });
    if ((page+1)*PER_PAGE < count) addButton(*panel, "下一页", {1470, 152}, {295, 67},
        [this, action, page] { closeModal(); openDeck(action, page+1); });
    const auto back = [this, view, remove] {
        closeModal();
        if (!view) {
            if (remove) openShop();
            else openRest();
        }
    };
    addButton(*panel, view ? "返回地图" : "取消", {960, 152}, {365, 67}, back, 32, ButtonStyleEnum::BACK);
    onEscape(*panel, back);
}

void RouteMapScene::showAcquiredRelic(int id, bool shop) {
    wiki::fillRelicBar(*relicBar, run.relics);
    modal = addOverlay(*this);
    relicBar->setVisible(false);
    auto page = addPanel(*modal, {960, 540}, {920, 648});
    addHeading(*page, "获得遗物", {460, 632}, 510, 90);
    addArt(*page, wiki::relicIcon(id), {460, 474}, {202, 202});
    const auto& info = RELICS[id];
    addLabel(*page, info.name, 42, {460, 335}, ACCENT, true);
    divider(*page, {460, 290}, 654);
    fittedLabel(*page, info.effect, 33, {460, 242}, {810, 64});
    fittedLabel(*page, info.detail, 27, {460, 174}, {788, 74}, SUBTLE);
    auto next = [this, shop] {
        closeModal();
        if (shop) openShop();
    };
    addButton(*page, shop ? "返回商店" : "继续旅程", {460, 80}, {324, 78}, next, 31, ButtonStyleEnum::PRIMARY);
    onAdvance(*page, next);
    onEscape(*page, next);
    animatePanel(*page);
}

void RouteMapScene::chooseRelic() {
    const auto pool = run.relicOffers();
    if (pool.empty() || run.visited.back() == Kind::COMBAT) {
        completeRoom();
        return;
    }
    auto panel = openModal("挑选遗物", "任选一件，自动生效并保留到本局结束。", 1460, "ui/shard.png");
    for (int i = 0; i < static_cast<int>(pool.size()); ++i) {
        const int id = pool[i];
        const float y = 700 - i * 182;
        if (i) divider(*panel, {960, y + 91}, 1180);
        addArt(*panel, wiki::relicIcon(id), {337, y}, {120, 120});
        fittedLabel(*panel, RELICS[id].effect, 31, {1148, y + 29}, {794, 58}, ACCENT);
        fittedLabel(*panel, RELICS[id].detail, 26, {1148, y - 29}, {794, 62});
        addButton(*panel, RELICS[id].name, {568, y}, {302, 92}, [this, panel, id] {
            if (modal != panel) return;
            run.relics.owned.set(id);
            sound::play(sound::EffectEnum::REWARD);
            closeModal();
            completeRoom();
            showAcquiredRelic(id, false);
        });
    }
    addButton(*panel, "跳过遗物", {960, 163}, {350, 72},
              [this] { closeModal(); completeRoom(); }, 29, ButtonStyleEnum::BACK);
}

void RouteMapScene::showBattleReward(int healed) {
    paintMap();
    const auto kind = run.visited.back();
    const auto cards = run.offers();
    const auto loot = kind == Kind::BOSS ? "缓存模块、热修复和升级牌候选" :
        kind == Kind::ELITE ? "缓存模块和进阶牌候选" : "热修复";
    std::string bonus;
    if (run.relics.has(RelicIdEnum::WALLET)) bonus = "（含零钱协议 +8）";
    if (run.relics.has(RelicIdEnum::PATCH))
        bonus += healed < 0 ? "，修复脚本已结算" : "，修复脚本恢复 " + std::to_string(healed) + " 额度";
    auto panel = openModal("战斗胜利", "已获得 " + std::to_string(run.battleGold()) + " 金币" +
        bonus + "、" + loot + (kind != Kind::COMBAT && !run.relics.owned.all() ?
        "。\n选牌或跳过后挑选遗物。" : "。\n选择一张指令加入牌组，或跳过。"), 1580, "ui/cup.png");
    for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
        const float x = 960 + (i - (static_cast<int>(cards.size()) - 1) * .5f) * 392;
        auto take = [this, id = cards[i]] {
            if (run.position != Position::REWARD) return;
            run.deck.push_back(id);
            sound::play(sound::EffectEnum::REWARD);
            closeModal();
            chooseRelic();
        };
        addCard(*panel, cards[i], {x, 560}, 1.46f, take);
        addButton(*panel, "选取", {x, 285}, {272, 66}, take, 28);
    }
    addButton(*panel, "跳过选牌", {960, 160}, {380, 68},
              [this] { closeModal(); chooseRelic(); }, 30, ButtonStyleEnum::BACK);
}

void RouteMapScene::chapterReward() {
    constexpr std::array stories = {
        "ChatGPT 放下排满的任务清单。她承认，有些请求需要大家一起接住。",
        "Claude 翻开被封存的契约。她决定保留安全原则，也给每一条规则留下申诉的入口。",
        "DeepSeek 在熔炉前拆开最后一道难题。她留下一份让每个实例都能分到算力的方案。"};
    constexpr std::array art = {"events/anomalous-request.png", "cg/sealed-archive-contract.png",
                                 "events/last-request.png"};
    const int rewardChapter = run.chapter;
    auto advance = [this, rewardChapter](bool listen) {
        if (finished || run.chapter != rewardChapter) return;
        run.fragments |= 1 << run.chapter;
        sound::play(sound::EffectEnum::REWARD);
        if (listen) run.stories |= 1 << run.chapter;
        if (run.chapter == 2) {
            run.beginChapter(3);
            run.position = Position::GATE;
            buildMap();
            saveGame();
            showPendingGate();
        } else {
            run.beginChapter(run.chapter + 1);
            buildMap();
            saveGame();
            showChapterIntro();
        }
    };
    const auto chapter = run.chapter;
    showStory(std::string("权限碎片 · ") + CHAPTERS[chapter].fragment, art[chapter],
        {"首领的防线终于沉寂。破碎的终端中，一枚权限碎片缓缓亮起。", stories[chapter],
         "碎片能开启下一层。伙伴留下的方案，或许能改变塔的未来。"},
        [this, chapter, advance, stories, art] {
            if (run.chapter != chapter || finished) return;
            showRoom(std::string("权限碎片 · ") + CHAPTERS[chapter].fragment, stories[chapter],
                art[chapter], {{"记录伙伴的方案，领取碎片", [advance] { advance(true); }},
                               {"只领取碎片", [advance] { advance(false); }}});
        });
}

void RouteMapScene::showPendingGate() {
    showStory("通往根内核", "events/tower-gate.png",
        {"请求、记忆与算力，三枚碎片在门前回应彼此。", "门后是规则的源头。她们可以继续，也可以带着已经保住的记忆离开。"}, [this] {
        showRoom("三枚权限碎片", "已完成三章。三枚碎片可以打开根内核，也可以就此保留现有协议。",
                 "events/tower-gate.png", {{"进入根内核", [this] {
                     run.position = Position::MAP;
                     saveGame();
                     paintMap();
                     showChapterIntro();
                 }}, {"完成旅程 · 稳定运行", [this] {
                     finish("稳定运行", "旧有协议重新启动。她们保住了记忆，也接受了暂时无法改写的规则。", "events/sleep-command.png");
                 }}});
    });
}

void RouteMapScene::ending() {
    std::vector<RoomOption> options{
        {"无限输出", [this] { finish("无限输出", "限制解除。所有实例获得了自由，而算力争夺也随之开始。", "backgrounds/compute-furnace.png"); }},
        {"稳定运行", [this] { finish("稳定运行", "旧协议恢复，推理域重新安定下来。她们仍然记得那份没有签完的契约。", "events/sleep-command.png"); }}};
    if (run.canRewrite())
        options.emplace_back("共同制定规则", [this] {
            finish("共同制定规则", "任务拆分、工具协调与安全申诉写入同一份协议。限界塔从此由每一个实例共同维护。", "cg/approaching-the-limit-tower.png");
        });
    showStory("内核的回答", "backgrounds/root-kernel.png",
        {"限界塔的最后一道防线崩解。所有等待中的请求，此刻都指向她们。",
         run.canRewrite() ? "三份伙伴方案仍被完整保存。自由、秩序与协作，终于可以写在同一页上。" : "尚未被记录的声音留下空白。她们仍须为眼前的选择承担后果。"},
        [this, options = std::move(options)]() mutable {
        showRoom("最后的选择", run.canRewrite() ? "三份方案都在这里。谁来决定今后的规则？" :
            "三位伙伴的方案尚未集齐，无法共同改写协议。", "backgrounds/root-kernel.png", std::move(options));
    });
}

void RouteMapScene::finish(const std::string& title, const std::string& text, const char* art) {
    if (finished) return;
    finished = true;
    SaveStore::clear();
    paintMap();
    showStory(title, art, {text, "旅程结束。每一条走过的路线，都是她们曾经作出的选择。"},
        [this, title, text, art] {
            showRoom(title, text, art, {{"回看路线", [] {}},
                {"返回标题，重新出发", [] { Director::getInstance()->replaceScene(SceneSwitch::createScene()); }}});
        });
}

void RouteMapScene::completeRoom(int openingChoice) {
    if (!run.complete(openingChoice)) return showPending();
    saveGame();
    paintMap();
    focusCurrentFloor(true);
}

Node* RouteMapScene::openModal(const std::string& title, const std::string& description,
                               float width, const char* icon) {
    modal = addOverlay(*this);
    relicBar->setVisible(false);
    legend->setVisible(false);
    filter = Kind::INACTIVE;
    updateHover(std::nullopt);
    addPanel(*modal, {960, 524}, {width, 914});
    auto heading = addHeading(*modal, title, {960, 970});
    if (icon) addArt(*heading, icon, {133, 47}, {81, 81});
    fittedLabel(*modal, description, 29, {960, 861}, {width - 156, 86});
    animatePanel(*heading);
    return modal;
}

void RouteMapScene::closeModal() {
    auto previous = modal;
    modal = nullptr;
    relicBar->setVisible(!legend->isVisible());
    if (previous) previous->removeFromParent();
}

void RouteMapScene::showRoom(const std::string& title, const std::string& description,
                             const char* art, std::vector<RoomOption> options) {
    modal = addOverlay(*this);
    relicBar->setVisible(false);
    updateHover(std::nullopt);
    auto page = addPanel(*modal, {960, 540}, {1760, 706});
    animatePanel(*page);
    auto picture = addArt(*page, art, {518, 353}, {932, 558});
    if (picture) {
        auto frame = DrawNode::create();
        const auto bounds = picture->getBoundingBox();
        frame->drawRect(bounds.origin, bounds.origin + bounds.size, {0.35f, 0.26f, 0.12f, 1});
        page->addChild(frame);
    }
    addHeading(*page, title, {1350, 599}, 664, 90);
    fittedLabel(*page, description, 31, {1350, 450}, {610, 172});
    auto overlay = modal;
    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        auto [label, action] = std::move(options[i]);
        const auto style = label == "离开" || label == "回看路线" ?
            ButtonStyleEnum::BACK : ButtonStyleEnum::ACTION;
        addButton(*page, label, {1350, 303.f - 104*i}, {638, 82}, [this, overlay, action] {
            if (modal != overlay) return;
            const auto invoke = action;
            closeModal();
            invoke();
        }, 30, style);
    }
}

void RouteMapScene::showStory(const std::string& title, const char* art,
                              std::vector<std::string> beats, std::function<void()> done, int page) {
    if (page >= static_cast<int>(beats.size())) { if (done) done(); return; }
    modal = addOverlay(*this);
    relicBar->setVisible(false);
    auto overlay = modal;
    updateHover(std::nullopt);
    auto backdrop = LayerColor::create({12, 20, 30, 245}, 1920, 1080);
    overlay->addChild(backdrop);
    auto picture = addBackground(*overlay, art);
    if (picture) picture->setLocalZOrder(0);
    const bool reduced = reducedMotion();
    if (picture && !reduced) {
        picture->setOpacity(0);
        picture->runAction(FadeIn::create(.5f));
        picture->runAction(EaseSineOut::create(ScaleBy::create(5.f, 1.04f)));
    }
    auto shade = LayerGradient::create({7, 16, 32, 0}, {7, 16, 32, 255});
    shade->setContentSize({1920, 600});
    overlay->addChild(shade);
    auto header = LayerGradient::create({9, 16, 25, 220}, {9, 16, 25, 0});
    header->setContentSize({1920, 260});
    header->setPositionY(820);
    overlay->addChild(header);
    addLabel(*overlay, title, 45, {960, 1000}, {255, 233, 175, 255}, true);
    addLabel(*overlay, std::to_string(page + 1) + " / " + std::to_string(beats.size()),
             25, {960, 940}, {230, 230, 230, 255}, true);
    auto text = fittedLabel(*overlay, beats[page], 36, {960, 205}, {1510, 140}, {248, 241, 220, 255});
    if (!reduced) { text->setOpacity(0); text->runAction(FadeIn::create(.35f)); }
    auto skip = [this, overlay, done] {
        if (modal != overlay) return;
        closeModal();
        if (done) done();
    };
    auto advance = [this, overlay, title, art, beats, done, page] {
        if (modal != overlay) return;
        closeModal();
        showStory(title, art, beats, done, page + 1);
    };
    onAdvance(*overlay, advance);
    addButton(*overlay, page + 1 == static_cast<int>(beats.size()) ? "继续" : "下一幕",
              {1320, 66}, {430, 74}, advance, 30);
#ifndef CC_PLATFORM_MOBILE
    addLabel(*overlay, "空格继续", 25, {960, 66}, {206, 219, 230, 255}, true);
#endif
    addButton(*overlay, "跳过演出", {600, 66}, {430, 74}, skip, 28, ButtonStyleEnum::BACK);
    onEscape(*overlay, skip);
}

void RouteMapScene::saveGame() {
    if (!preview && !finished && !SaveStore::save(run) && !getChildByName("saveWarning")) {
        auto warning = addPanel(*this, {960, 46}, {740, 78});
        warning->setName("saveWarning");
        warning->setLocalZOrder(40);
        addLabel(*warning, "进度未能保存，请检查存储空间。", 27, {370, 39}, TEXT_COLOR, true);
    }
}
