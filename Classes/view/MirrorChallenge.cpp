#include "view/MirrorChallenge.h"

#include "components/ToolKits.h"
#include "components/AnimatedRoleSprite.h"
#include "core/roles/BaseRole.h"
#include "view/SceneSwitch.h"

#include <array>
#include <cassert>
#include <random>
#include <vector>

USING_NS_CC;

namespace {
using namespace TOOLKITS;
constexpr std::array NAMES = {"DeepSeek · 推演回声", "ChatGPT · 历史重放", "Claude · 镜像契约"};
constexpr std::array RULES = {
    "记住亮起顺序，再按原顺序点击。",
    "记住亮起顺序，再按相反顺序点击。",
    "保持时间顺序，将每个位置左右镜像后点击。"};
constexpr std::array SYMBOLS = {"推演", "工具", "誓约", "缓存", "请求", "记忆"};
constexpr std::array ICONS = {"hud/battle/insight.png", "hud/battle/tools.png", "hud/battle/oath.png",
                            "hud/battle/defend.png", "route/markers/event.png", "route/markers/rest.png"};

int expected(const std::vector<int>& sequence, int role, int step) {
    const int value = sequence[role == 1 ? sequence.size() - 1 - step : step];
    return role == 2 ? value / 3 * 3 + 2 - value % 3 : value;
}

// 挑战有独立的展示、输入和结果阶段，继承 Scene 后可整体切换。final 表示这里已经给出完整玩法，override 检查初始化签名。
// 阶段用一个枚举表达，同一时刻只处于一种状态，能清楚区分观看演示和接受作答的时间。
class MirrorChallenge final : public Scene {
public:
    CREATE_FUNC(MirrorChallenge);
    bool init() override {
        if (!Scene::init()) return false;
        setName("mirrorChallenge");
        setOnEnterCallback([] { sound::playMusic(sound::MusicEnum::MIRROR); });
        assert(expected({0, 4, 2}, 0, 1) == 4);
        assert(expected({0, 4, 2}, 1, 0) == 2);
        assert(expected({0, 4, 2}, 2, 0) == 2);
        assert(expected({0, 4, 2}, 2, 1) == 4);
        assert(expected({0, 4, 2}, 2, 2) == 0);
        choose();
        auto keyboard = EventListenerKeyboard::create();
        keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
            const int index = static_cast<int>(key) - static_cast<int>(EventKeyboard::KeyCode::KEY_1);
            if (index >= 0 && index < 6) press(index);
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
        scheduleUpdate();
        onEscape(*this, [] { Director::getInstance()->replaceScene(SceneSwitch::createScene()); });
        return true;
    }

private:
    // 用互斥阶段表达当前允许的操作，避免多个开关组合出矛盾状态。
    enum class PhaseEnum { CHOOSE, WATCH, INPUT, RESULT };
    PhaseEnum phase = PhaseEnum::CHOOSE;
    int role = 0, round = 0, quota = 3, step = 0, lit = -1;
    float elapsed = 0, remaining = 0, feedbackLeft = 0;
    std::mt19937 random{std::random_device{}()};
    std::vector<int> sequence;
    std::array<ui::Button*, 6> tiles{};
    std::array<DrawNode*, 6> glows{};
    DrawNode* timer = nullptr;
    Label* status = nullptr;
    Label* message = nullptr;

    void addCompanion(Node& parent, int id, Vec2 point, Size frame, bool mirror = false) {
        auto character = createRole(static_cast<RoleIdEnum>(id));
        auto sprite = AnimatedRoleSprite::create(character->getSpritePath(), character->getAnimationFile());
        if (!sprite) { addArt(parent, ICONS[id], point, frame); return; }
        const auto size = sprite->getTextureRect().size;
        const auto offset = sprite->getAnchorPointInPoints() - sprite->getOffsetPosition();
        const float scale = std::min(frame.width / size.width, frame.height / size.height);
        sprite->setScale(scale);
        sprite->setPosition(point.x + (offset.x - size.width * .5f) * scale,
                            point.y + (offset.y - size.height * .5f) * scale);
        sprite->setFlippedX(mirror);
        if (mirror) { sprite->setOpacity(110); sprite->setColor({150, 219, 255}); }
        if (reducedMotion()) sprite->stopAnimation();
        parent.addChild(sprite);
    }

    void base(const std::string& title) {
        removeAllChildren();
        feedbackLeft = 0;
        tiles.fill(nullptr);
        glows.fill(nullptr);
        timer = nullptr;
        addBackground(*this, "backgrounds/context-archive.png");
        addChild(LayerColor::create({10, 22, 42, 190}, 1920, 1080));
        addLabel(*this, title, 54, {960, 997}, {255, 229, 169, 255}, true);
        addButton(*this, "返回标题", {1690, 72}, {355, 68}, [] {
            Director::getInstance()->replaceScene(SceneSwitch::createScene());
        }, 27, ButtonStyleEnum::BACK);
    }

    void choose() {
        phase = PhaseEnum::CHOOSE;
        base("镜像回廊 · 平行实例试炼");
        addLabel(*this, "三轮回声，长度 3 → 4 → 5。共享 3 点额度，失误或超时损失 1 点。",
                 30, {960, 898}, Color4B::WHITE, true);
        addLabel(*this, "先观察闪光，提示“轮到你”后点击符号。没有存档和主线奖励，可随时重试。",
                 28, {960, 839}, {220, 230, 235, 255}, true);
        for (int i = 0; i < 3; ++i) {
            auto panel = addPanel(*this, {385.f + 575 * i, 496}, {520, 530});
            addArt(*panel, "ui/sky-window.png", {260, 408}, {315, 163});
            addCompanion(*panel, i, {260, 408}, {270, 160});
            addLabel(*panel, NAMES[i], 33, {260, 285}, ACCENT, true);
            auto rule = addLabel(*panel, RULES[i], 31, {260, 191}, TEXT_COLOR, true);
            rule->setDimensions(460, 100);
            rule->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
            addButton(*panel, "进入回廊", {260, 71}, {370, 74}, [this, i] {
                role = i; quota = 3; round = 0; nextRound();
            }, 30);
        }
    }

    void nextRound() {
        ++round;
        sequence.clear();
        for (int i = 0; i < round + 2; ++i)
            sequence.push_back(std::uniform_int_distribution<int>(0, 5)(random));
        step = 0;
        elapsed = 0;
        lit = -1;
        phase = PhaseEnum::WATCH;
        feedbackLeft = 0;
        base(NAMES[role]);
        addCompanion(*this, role, {205, 475}, {260, 400});
        addCompanion(*this, role, {1715, 475}, {260, 400}, true);
        addLabel(*this, "本体", 28, {205, 245}, {215, 236, 255, 255}, true);
        addLabel(*this, "平行实例", 28, {1715, 245}, {166, 214, 241, 255}, true);
        addLabel(*this, RULES[role], 32, {960, 900}, Color4B::WHITE, true);
        status = addLabel(*this, "", 32, {960, 830}, {255, 224, 158, 255}, true);
        message = addLabel(*this, "观察回声 · 输入将在演示结束后开放", 33, {960, 745}, Color4B::WHITE, true);
        for (int i = 0; i < 6; ++i) {
            const Vec2 point{570.f + i % 3 * 390, 580.f - i / 3 * 240};
            auto tile = addButton(*this, SYMBOLS[i], point, {310, 174}, [this, i] { press(i); }, 36);
            tile->setName("mirrorTile" + std::to_string(i));
            tiles[i] = tile;
            tile->setTitleFontSize(32);
            addLabel(*tile, std::to_string(i + 1), 24, {36, 139}, {255, 234, 177, 255}, true);
            auto glow = DrawNode::create();
            const Vec2 edge[] = {{9, 50}, {49, 10}, {261, 10}, {301, 50},
                                 {301, 124}, {261, 164}, {49, 164}, {9, 124}};
            glow->drawPolygon(edge, 8, {1.f, .83f, .2f, .15f}, 3.f, {1.f, .86f, .36f, 1.f});
            tile->addChild(glow, 5);
            glow->setVisible(false);
            glows[i] = glow;
        }
        addLabel(*this, "点选符号 · 每轮 15 秒 · 失误扣 1 额度，自动重播当前回声",
                 27, {960, 160}, {220, 230, 235, 255}, true);
        timer = DrawNode::create();
        addChild(timer);
        updateStatus();
    }

    void highlight(int index) {
        if (index == lit) return;
        lit = index;
        if (index >= 0 && phase == PhaseEnum::WATCH) playNote(index);
        const bool reduced = reducedMotion();
        for (int i = 0; i < 6; ++i) {
            tiles[i]->setTitleText(i == index ? std::string("◆  ") + SYMBOLS[i] + "  ◆" : SYMBOLS[i]);
            tiles[i]->setTitleColor(i == index ? Color3B(255, 227, 112) : Color3B::WHITE);
            glows[i]->setVisible(i == index);
            tiles[i]->setOpacity(i == index || phase == PhaseEnum::INPUT ? 255 : 175);
            tiles[i]->setScale(!reduced && i == index ? 1.06f : 1.f);
        }
    }

    void playNote(int index) {
        auto first = static_cast<unsigned>(sound::EffectEnum::NOTE_1);
        sound::play(static_cast<sound::EffectEnum>(first + index));
    }

    void updateStatus() {
        status->setString("第 " + std::to_string(round) + " / 3 轮    额度 " + std::to_string(quota) +
            " / 3    回应 " + std::to_string(step) + " / " + std::to_string(sequence.size()) +
            (phase == PhaseEnum::INPUT ? "    剩余 " + std::to_string(static_cast<int>(remaining + .99f)) + " 秒" : ""));
    }

    void failAttempt(const char* reason) {
        --quota;
        if (quota == 0) { result(false); return; }
        sound::play(sound::EffectEnum::DENY);
        step = 0;
        phase = PhaseEnum::WATCH;
        elapsed = -1.f;
        feedbackLeft = 0;
        highlight(-1);
        message->setTextColor({255, 175, 145, 255});
        message->setString(std::string(reason) + " · 扣除 1 额度，正在重播同一段回声");
        updateStatus();
    }

    void press(int index) {
        if (phase != PhaseEnum::INPUT) return;
        if (index != expected(sequence, role, step)) { failAttempt("镜像不匹配"); return; }
        playNote(index);
        highlight(index);
        feedbackLeft = .25f;
        ++step;
        if (step == static_cast<int>(sequence.size())) {
            if (round == 3) result(true);
            else nextRound();
            return;
        }
        message->setTextColor({151, 245, 209, 255});
        message->setString("回应正确 · 继续下一个符号");
        updateStatus();
    }

    void update(float dt) override {
        if (getChildByName("lanLobby")) return;
        if (feedbackLeft > 0) {
            feedbackLeft -= dt;
            if (feedbackLeft <= 0) highlight(-1);
        }
        if (timer && (phase == PhaseEnum::WATCH || phase == PhaseEnum::INPUT)) {
            timer->clear();
            timer->drawSolidRect({415, 205}, {1505, 213}, {.18f, .27f, .36f, 1});
            const float fraction = phase == PhaseEnum::INPUT ? std::clamp(remaining / 15.f, 0.f, 1.f) :
                std::clamp((elapsed - .8f) / sequence.size(), 0.f, 1.f);
            timer->drawSolidRect({415, 205}, {415 + 1090 * fraction, 213},
                remaining < 5 && phase == PhaseEnum::INPUT ? Color4F(1.f, .45f, .3f, 1) : Color4F(.35f, .86f, .85f, 1));
        }
        if (phase == PhaseEnum::WATCH) {
            elapsed += dt;
            const float start = .8f;
            const float interval = 1.f;
            const int index = static_cast<int>((elapsed - start) / interval);
            if (elapsed < start) return;
            if (index >= static_cast<int>(sequence.size())) {
                phase = PhaseEnum::INPUT;
                lit = -2;
                highlight(-1);
                remaining = 15;
                message->setTextColor({151, 245, 209, 255});
                message->setString("轮到你 · 点击符号或按数字键 1–6");
                updateStatus();
            } else highlight(elapsed - start - index * interval < .65f ? sequence[index] : -1);
        } else if (phase == PhaseEnum::INPUT) {
            remaining -= dt;
            if (remaining <= 0) failAttempt("回应超时");
            else if (static_cast<int>(remaining + dt + .99f) != static_cast<int>(remaining + .99f)) updateStatus();
        }
    }

    void result(bool won) {
        sound::play(won ? sound::EffectEnum::WIN : sound::EffectEnum::LOSS);
        phase = PhaseEnum::RESULT;
        base(won ? "镜像回廊 · 同步完成" : "镜像回廊 · 实例失步");
        auto panel = addPanel(*this, {960, 535}, {1250, 650});
        addArt(*panel, won ? "ui/cup.png" : "hud/heart.png", {625, 510}, {140, 140});
        addLabel(*panel, won ? "你辨认出了历史与镜像，也保留了自己的回答。" : "额度耗尽。平行实例仍在等待下一次回应。",
                 35, {625, 360}, TEXT_COLOR, true);
        addLabel(*panel, "完成 " + std::to_string(won ? 3 : round - 1) + " / 3 轮 · 剩余额度 " + std::to_string(quota),
                 30, {625, 280}, ACCENT, true);
        addButton(*panel, "同角色重试", {390, 135}, {390, 78}, [this] {
            quota = 3; round = 0; nextRound();
        }, 31);
        addButton(*panel, "选择其他伙伴", {865, 135}, {390, 78}, [this] { choose(); }, 31);
    }
};
}

Scene* createMirrorChallenge() { return MirrorChallenge::create(); }
