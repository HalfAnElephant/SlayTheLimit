#include "view/Sound.h"

#include "audio/include/AudioEngine.h"
#include "components/ToolKits.h"
#include "network/LanRoom.h"
#include "view/Coop.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <utility>

namespace sound {
namespace {
using namespace cocos2d;
using Clock = std::chrono::steady_clock;
constexpr std::array MUSIC = {
    "audio/title.mp3", "audio/journey.mp3", "audio/mirror.mp3", "audio/battle.mp3",
    "audio/tower.mp3", "audio/opening.mp3"};
constexpr std::array EFFECTS = {
    "audio/tap.mp3", "audio/back.mp3", "audio/paper.mp3", "audio/cast.mp3",
    "audio/hit.mp3", "audio/shield.mp3", "audio/spell.mp3", "audio/turn.mp3",
    "audio/coin.mp3", "audio/heal.mp3", "audio/reward.mp3", "audio/request.mp3",
    "audio/deny.mp3", "audio/win.mp3", "audio/loss.mp3", "audio/note1.mp3",
    "audio/note2.mp3", "audio/note3.mp3", "audio/note4.mp3", "audio/note5.mp3", "audio/note6.mp3"};
static_assert(MUSIC.size() == static_cast<unsigned>(MusicEnum::OPENING) + 1);
static_assert(EFFECTS.size() == static_cast<unsigned>(EffectEnum::NOTE_6) + 1 && EFFECTS.size() <= 32);

// 音量与静音状态分开保存，解除静音时可找回先前档位。键名用指向只读字符的指针，运行中的 level 与 remembered 可以变化。
struct Channel {
    const char* key;
    const char* mutedKey;
    int level;
    int remembered;
};
Channel music{"musicVolume", "musicMuted", 60, 60};
Channel effects{"effectsVolume", "effectsMuted", 80, 80};
// 保存播放实例编号和上次触发时间。相同音效短时间重复触发时，可以分别判断是否已有实例和是否到了允许重播的时间。
struct Voice {
    int id = -1;
    Clock::time_point last;
};
std::array<Voice, EFFECTS.size()> voices;
MusicEnum track = MusicEnum::TITLE;
int current = -1, previous = -1;
float mix = 1;
unsigned pending = 0;
bool paused = false;
bool available = false;

void adjustMusic() {
    const float volume = music.level * .01f;
    AudioEngine::setVolume(current, volume * mix);
    AudioEngine::setVolume(previous, volume * (1 - mix));
}

void fade(float dt) {
    mix = std::min(1.f, mix + dt / .55f);
    adjustMusic();
    if (mix < 1) return;
    AudioEngine::stop(std::exchange(previous, -1));
    Director::getInstance()->getScheduler()->unschedule("sound.fade", &music);
}

void emit(unsigned index) {
    if (!available || effects.level == 0) return;
    auto& voice = voices[index];
    auto now = Clock::now();
    if (now - voice.last < std::chrono::milliseconds(65)) return;
    voice.last = now;
    AudioEngine::stop(voice.id);
    voice.id = AudioEngine::play2d(EFFECTS[index], false, effects.level * .01f);
}

void save(Channel& channel) {
    if (auto prefs = UserDefault::getInstance()) {
        prefs->setIntegerForKey(channel.key, channel.remembered);
        prefs->setBoolForKey(channel.mutedKey, channel.level == 0);
        prefs->flush();
    }
    if (&channel == &effects) emit(static_cast<unsigned>(EffectEnum::TAP));
}

void addLevel(Node& parent, float y, Channel& channel, const char* name) {
    using namespace TOOLKITS;
    const float x = parent.getContentSize().width / 2;
    addLabel(parent, name, 32, {x - 470, y});
    auto number = addLabel(parent, "", 30, {x + 206, y}, ACCENT, true);
    auto mute = addButton(parent, "", {x + 370, y}, {206, 78}, [] {}, 28, ButtonStyleEnum::BACK);
    auto meter = ui::Layout::create();
    meter->setContentSize({470, 92});
    meter->setPosition({x - 327, y - 46});
    meter->setTouchEnabled(true);
    parent.addChild(meter);
    auto bar = DrawNode::create();
    meter->addChild(bar);
    auto update = [&channel, bar, number, mute](int level) {
        channel.level = std::clamp(level, 0, 100);
        if (channel.level) channel.remembered = channel.level;
        if (&channel == &music) adjustMusic();
        else for (const auto& voice : voices) AudioEngine::setVolume(voice.id, channel.level * .01f);
        number->setString(std::to_string(channel.level) + "%");
        mute->setTitleText(channel.level ? "静音" : "恢复");
        float thumb = 20 + channel.level * 4.3f;
        bar->clear();
        bar->drawSolidRect({20, 40}, {450, 52}, Color4F(.57f, .63f, .63f, 1));
        bar->drawSolidRect({20, 40}, {thumb, 52}, REACHABLE);
        bar->drawDot({thumb, 46}, 20, Color4F(.04f, .29f, .34f, 1));
        bar->drawDot({thumb, 46}, 13, Color4F(.99f, .85f, .51f, 1));
    };
    update(channel.level);
    mute->addClickEventListener([update, &channel](Ref*) {
        if (isCoopInput()) return;
        update(channel.level ? 0 : channel.remembered);
        save(channel);
    });
    meter->addTouchEventListener([meter, update, &channel, before = 0](Ref*, ui::Widget::TouchEventType type) mutable {
        if (isCoopInput()) return;
        using Type = ui::Widget::TouchEventType;
        if (type == Type::CANCELED) { update(before); return; }
        if (type == Type::BEGAN) before = channel.level;
        auto point = type == Type::BEGAN ? meter->getTouchBeganPosition() :
                     type == Type::MOVED ? meter->getTouchMovePosition() : meter->getTouchEndPosition();
        update(static_cast<int>(std::round((meter->convertToNodeSpace(point).x - 20) / 4.3f)));
        if (type == Type::ENDED) save(channel);
    });
}
}  // namespace

void initialize() {
    if (auto prefs = UserDefault::getInstance()) {
        for (auto channel : {&music, &effects}) {
            channel->remembered = std::clamp(prefs->getIntegerForKey(channel->key, channel->level), 1, 100);
            channel->level = prefs->getBoolForKey(channel->mutedKey, false) ? 0 : channel->remembered;
        }
    }
    available = AudioEngine::isEnabled() && AudioEngine::lazyInit();
    if (available) for (const char* file : EFFECTS) AudioEngine::preload(file);
}

void playMusic(MusicEnum next) {
    if (track == next && current != -1) return;
    bool opening = track == MusicEnum::OPENING || next == MusicEnum::OPENING;
    track = next;
    paused = false;
    if (!available) return;
    auto scheduler = Director::getInstance()->getScheduler();
    scheduler->unschedule("sound.fade", &music);
    AudioEngine::stop(previous);
    previous = current;
    if (opening) AudioEngine::stop(std::exchange(previous, -1));
    mix = previous == -1 ? 1.f : 0.f;
    current = AudioEngine::play2d(MUSIC[static_cast<unsigned>(track)], track != MusicEnum::OPENING,
                                  music.level * .01f * mix);
    if (previous != -1) scheduler->schedule(fade, &music, 0.f, false, "sound.fade");
}

void play(EffectEnum effect) {
    auto index = static_cast<unsigned>(effect);
    pending |= 1u << index;
    emit(index);
}

void pauseOpening(bool pause) {
    if (track != MusicEnum::OPENING) return;
    paused = pause;
    if (pause) AudioEngine::pause(current);
    else AudioEngine::resume(current);
}

float openingTime() {
    if (paused) AudioEngine::pause(current);
    if (AudioEngine::getState(current) == AudioEngine::AudioState::INITIALIZING) return -1.f;
    return AudioEngine::getCurrentTime(current);
}

bool musicMuted() { return music.level == 0; }

void toggleMusic() {
    if (music.level) { music.remembered = music.level; music.level = 0; }
    else music.level = music.remembered;
    adjustMusic();
    save(music);
}

void suspend() {
    for (auto& voice : voices) AudioEngine::stop(std::exchange(voice.id, -1));
    pending = 0;
    AudioEngine::pauseAll();
}

void resume() {
    AudioEngine::resumeAll();
    if (paused) AudioEngine::pause(current);
}

void addControls(cocos2d::Node& parent, float centerY) {
    addLevel(parent, centerY + 50, music, "背景音乐");
    addLevel(parent, centerY - 50, effects, "操作音效");
}

lan::FrameSound takeFrameSound() {
    return {static_cast<unsigned>(track), std::exchange(pending, 0u)};
}

void playFrameSound(lan::FrameSound cues) {
    if (cues.music >= static_cast<unsigned>(MusicEnum::OPENING)) return;
    playMusic(static_cast<MusicEnum>(cues.music));
    // 对端只能选择本地音色，每帧至多同时响三声。
    int left = 3;
    for (unsigned i = 0; i < EFFECTS.size() && left; ++i) {
        if (!(cues.effects & (1u << i))) continue;
        emit(i);
        --left;
    }
}
}  // namespace sound
