#include "view/Opening.h"

#include "components/AnimatedRoleSprite.h"
#include "components/ToolKits.h"
#include "core/roles/BaseRole.h"

#include <array>
#include <cmath>
#include <cstdint>

namespace {
using namespace cocos2d;
using namespace TOOLKITS;
struct Shot {
    float end;
    const char* image;
    const char* caption;
    float from, to, pan;
};

constexpr Shot SHOTS[] = {
    {6.80f, "events/last-request.png", "opening/letter.png", 1.26f, 1.02f, 0},
    {11.4f, "backgrounds/cover.png", "opening/limit.png", 1.f, 1.07f, -47},
    {16.f, "cg/sealed-archive-contract.png", "opening/memory.png", 1.19f, 1.01f, 0},
    {19.8f, "backgrounds/prompt-gateway.png", "opening/keeper.png", 1.11f, 1.18f, -71},
    {23.6f, "backgrounds/context-archive.png", "opening/scribe.png", 1.17f, 1.08f, 68},
    {27.4f, "backgrounds/compute-furnace.png", "opening/weaver.png", 1.10f, 1.19f, -70},
    {29.2f, "events/tower-gate.png", nullptr, 1.02f, 1.32f, 0},
    {35.f, "cg/approaching-the-limit-tower.png", "opening/tower.png", 1.15f, 1.f, 0},
    {40.f, "backgrounds/root-kernel.png", "opening/answer.png", 1.06f, 1.23f, 0}
};
constexpr auto DURATION = SHOTS[std::size(SHOTS) - 1].end;
constexpr std::array CAST = {RoleIdEnum::GPT, RoleIdEnum::CLAUDE, RoleIdEnum::DEEP_SEEK};
static_assert([] {
    for (size_t i = 1; i < std::size(SHOTS); ++i)
        if (SHOTS[i].end <= SHOTS[i - 1].end) return false;
    return true;
}());

float smooth(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

class Opening final : public ui::Layout {
public:
    CREATE_FUNC(Opening);
    bool init() override {
        if (!ui::Layout::init()) return false;
        setName("opening");
        setContentSize({1920, 1080});
        setTouchEnabled(true);
        setSwallowTouches(true);
        addBackground(*this, {3, 7, 16, 255});
        stage = Node::create();
        stage->setContentSize(getContentSize());
        stage->setCascadeOpacityEnabled(true);
        addChild(stage);
        for (float y : {0.f, 984.f}) {
            auto bar = LayerColor::create({3, 7, 16, 255}, 1920, 96);
            bar->setPositionY(y);
            addChild(bar);
        }
        addLabel(*this, "序章    /    未署名的请求", 29, {65, 1030}, {238, 214, 164, 255});
        addLabel(*this, "SLAY  THE  LIMIT", 25, {1700, 1030}, {216, 204, 175, 255}, true);
        auto rail = DrawNode::create();
        rail->drawSolidRect({62, 46}, {871, 50}, {.21f, .25f, .34f, 1});
        for (auto shot : SHOTS) rail->drawDot({62 + 809 * shot.end / DURATION, 48}, 4, {.7f, .67f, .54f, 1});
        addChild(rail);
        progress = LayerColor::create({249, 211, 136, 255}, 809, 4);
        progress->setAnchorPoint({0, 0});
        progress->setPosition(62, 46);
        addChild(progress);
        auto mute = control(1012, 235, musicLabel());
        mute->addClickEventListener([this, mute](Ref*) {
            sound::toggleMusic();
            mute->setTitleText(musicLabel());
        });
        toggle = control(1460, 178, "暂停");
        toggle->addClickEventListener([this](Ref*) { pauseFilm(); });
        control(1724, 255, "跳过序章")->addClickEventListener([this](Ref*) { close(); });
        onEscape(*this, [this] { close(); });
        onAdvance(*this, [this] { pauseFilm(); });
        loadShot();
        drawShot();
        scheduleUpdate();
        return true;
    }

    void addReader(const std::function<void()>& read) {
        control(1240, 220, "逐幕阅读")->addClickEventListener([this, read](Ref*) {
            close();
            read();
        });
    }

    void update(float dt) override {
        const float clock = sound::openingTime();
        if (paused) return;
        // 无声设备仍靠画面时钟前进。纹理加载落后时跟上配乐，绝不倒放。
        elapsed = std::max(elapsed + dt, clock);
        if (elapsed >= DURATION) { close(); return; }
        if (elapsed >= SHOTS[index].end) {
            do { ++index; } while (elapsed >= SHOTS[index].end);
            loadShot();
        }
        drawShot();
    }

private:
    bool reduced = reducedMotion(), paused = false, cast = false;
    int index = 0;
    float elapsed = 0, fit = 1;
    Node* stage = nullptr;
    LayerColor* progress = nullptr;
    ui::Button* toggle = nullptr;
    Sprite *picture = nullptr, *caption = nullptr, *dial = nullptr, *flare = nullptr, *logo = nullptr;
    AnimatedRoleSprite* actor = nullptr;
    std::array<Sprite*, 3> fragments{};
    std::array<Sprite*, 48> dust{};

    const char* musicLabel() const { return sound::musicMuted() ? "音乐   关" : "音乐   开"; }

    ui::Button* control(float x, float width, const char* text) {
        auto item = ui::Button::create();
        item->ignoreContentAdaptWithSize(false);
        item->setContentSize({width, 96});
        item->setPosition({x, 48});
        item->setTitleFontName("Arial");
        item->setTitleFontSize(32);
        item->setTitleText(text);
        item->setTitleColor({255, 230, 184});
        item->setPressedActionEnabled(true);
        addChild(item);
        return item;
    }

    void pauseFilm() {
        paused = !paused;
        if (actor) {
            if (paused) actor->pause();
            else actor->resume();
        }
        sound::pauseOpening(paused);
        toggle->setTitleText(paused ? "继续" : "暂停");
    }

    void close() {
        if (auto prefs = UserDefault::getInstance()) {
            prefs->setBoolForKey("openingSeen", true);
            prefs->flush();
        }
        sound::playMusic(sound::MusicEnum::TITLE);
        stage->removeAllChildren();
        Director::getInstance()->getTextureCache()->removeUnusedTextures();
        removeFromParent();
    }

    bool portrait() const { return index >= 3 && index <= 5; }

    void loadShot() {
        stage->removeAllChildren();
        actor = nullptr;
        logo = nullptr;
        cast = false;
        const auto& shot = SHOTS[index];
        picture = addBackground(*stage, shot.image);
        if (picture) {
            fit = picture->getScale();
            if (index == 8) picture->setColor({84, 88, 135});
        }
        addBackground(*stage, portrait() || index == 1 ? "opening/shade.png" : "opening/veil.png");
        dial = addArt(*stage, "opening/orrery.png", {}, {980, 980});
        flare = addArt(*stage, "opening/glow.png", {}, {450, 450});
        if (flare) flare->setColor(index == 0 || index == 3 || index == 5 || index == 7 ?
                                   Color3B(123, 222, 255) : Color3B(255, 188, 92));
        if (portrait()) {
            auto role = createRole(CAST[index - 3]);
            actor = AnimatedRoleSprite::create(role->getSpritePath(), role->getAnimationFile(), .75f);
            if (actor) {
                stage->addChild(actor);
                if (reduced) actor->stopAnimation();
            }
        }
        if (index == 6)
            for (auto& shard : fragments)
                shard = addArt(*stage, "effects/token-fragment.png", {}, {105, 105});
        if (index == 8) logo = addArt(*stage, "ui/title.png", {960, 600}, {870, 580});
        if (!reduced) for (size_t i = 0; i < dust.size(); ++i) {
            auto& mote = dust[i];
            float size = 10.f + i * 13 % 36;
            mote = addArt(*stage, "opening/spark.png", {}, {size, size});
            if (mote) mote->setColor(i % 3 ? Color3B(255, 218, 151) : Color3B(176, 223, 255));
        }
        caption = addArt(*stage, shot.caption, {}, {1920, 1080});
        if (caption) caption->setScale(CC_CONTENT_SCALE_FACTOR());
        // 只预读下一幕，避免把整段影片的高清背景都留在手机显存中。
        auto cache = Director::getInstance()->getTextureCache();
        if (index) cache->removeUnusedTextures();
        if (index + 1 < static_cast<int>(std::size(SHOTS))) {
            const auto& next = SHOTS[index + 1];
            cache->addImageAsync(next.image, nullptr);
            if (next.caption) cache->addImageAsync(next.caption, nullptr);
        }
    }

    void drawShot() {
        const auto& shot = SHOTS[index];
        const float start = index ? SHOTS[index - 1].end : 0;
        const float t = elapsed - start, left = shot.end - elapsed;
        const float p = reduced ? .5f : t / (shot.end - start);
        const float ease = reduced ? 1.f : smooth(t / .78f);
        const float cut = index >= 3 && index <= 6 ? .16f : .48f;
        const float light = reduced ? 1.f : smooth(t / cut) * smooth(left / cut);
        progress->setScaleX(elapsed / DURATION);
        stage->setOpacity(static_cast<std::uint8_t>(light * 255));
        if (picture) {
            picture->setScale(fit * (shot.from + (shot.to - shot.from) * p));
            picture->setPosition(960 + p * shot.pan, index == 1 ? 491 : 540);
        }
        const Vec2 center = portrait() ? Vec2(1390 + 97 * (1 - ease), 552) :
                            index == 1 ? Vec2(1492, 912) : index == 7 ? Vec2(1430, 757) :
                            Vec2(960, index == 6 ? 620 : 584);
        if (dial) {
            dial->setPosition(center);
            dial->setScale(CC_CONTENT_SCALE_FACTOR() * (portrait() ? .82f : index == 1 ? .57f : .92f));
            dial->setRotation(reduced ? 0 : (index % 2 ? -1 : 1) * (elapsed * 4 + 18 * (1 - ease)));
            dial->setOpacity(portrait() || index == 6 ? 162 : index == 8 ? 111 : 59);
        }
        if (actor) {
            actor->setPosition(center);
            actor->setScale(CC_CONTENT_SCALE_FACTOR() * (1.61f + .14f * p));
            if (!reduced && !cast && t >= .87f) {
                cast = true;
                actor->playAnimation("skill", AnimatedRoleSprite::PlaybackModeEnum::ONCE_THEN_IDLE, .68f);
            }
        }
        if (index == 6) for (int i = 0; i < 3; ++i) {
            if (!fragments[i]) continue;
            const float angle = 1.57f + i * 2.0944f + p * 2.8f;
            const float radius = 336 * (1 - smooth((p - .25f) / .61f));
            fragments[i]->setPosition(center + Vec2(std::cos(angle), std::sin(angle)) * radius);
            fragments[i]->setRotation(52 - 105 * p);
        }
        if (flare) {
            const float burst = index == 6 ? 10 * smooth((p - .66f) / .31f) : 0;
            flare->setPosition(center);
            flare->setScale(CC_CONTENT_SCALE_FACTOR() * (1.7f + .4f * std::sin(8 * p) + burst));
            flare->setOpacity(portrait() ? 132 : 230);
            flare->setLocalZOrder(index == 6 ? 1 : 0);
        }
        if (logo) {
            logo->setScale(CC_CONTENT_SCALE_FACTOR() * (.82f + .08f * ease));
            logo->setPositionY(600 - 35 * (1 - ease));
        }
        if (!reduced) for (int i = 0; i < static_cast<int>(dust.size()); ++i) {
            if (!dust[i]) continue;
            const float depth = (i % 5 + 1) * .2f;
            float x = i * 491 % 1920 + 36 * std::sin(i + elapsed * .55f);
            float y = std::fmod(i * 281 + elapsed * (35 + depth * 89), 1080.f);
            dust[i]->setPosition(x, y);
            dust[i]->setOpacity(static_cast<std::uint8_t>((111 + 98 * std::sin(i * 4 + elapsed * 2)) * depth));
        }
        if (caption) {
            const float reveal = reduced ? 1 : smooth((t - (index == 8 ? 1.1f : .28f)) / .58f);
            const bool side = portrait() || index == 1;
            caption->setOpacity(static_cast<std::uint8_t>(255 * reveal));
            caption->setPosition(side ? 608 - 52 * (1 - reveal) : 960,
                                 side ? 539 : (index == 8 ? 233 : 242) - 26 * (1 - reveal));
        }
    }
};
}  // namespace

void showOpening(cocos2d::Scene& scene, const std::function<void()>& read) {
    if (scene.getChildByName("opening")) return;
    auto film = Opening::create();
    if (!film) { read(); return; }
    film->addReader(read);
    scene.addChild(film, 500);
    sound::playMusic(sound::MusicEnum::OPENING);
}
