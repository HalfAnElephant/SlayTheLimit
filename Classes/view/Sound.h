#pragma once
// 音乐和短音效使用不同枚举，编译器能发现传错类别的调用。上层按语义选声音，资源路径和播放实例留在实现中。

namespace cocos2d { class Node; }
namespace lan { struct FrameSound; }

namespace sound {
// 背景音乐跟随场景持续播放，单独使用一种枚举可防止误传短音效编号。
enum class MusicEnum : unsigned { TITLE, JOURNEY, MIRROR, BATTLE, TOWER, OPENING };
// 同一时刻可能出现多个操作音效。用具名枚举让调用点只表达事件，无需依赖音频文件名。
enum class EffectEnum : unsigned {
    TAP, BACK, PAPER, CAST, HIT, SHIELD, SPELL, TURN, COIN, HEAL, REWARD, REQUEST, DENY,
    WIN, LOSS, NOTE_1, NOTE_2, NOTE_3, NOTE_4, NOTE_5, NOTE_6
};

void initialize();
void playMusic(MusicEnum music);
void play(EffectEnum effect);
void pauseOpening(bool pause);
float openingTime();
bool musicMuted();
void toggleMusic();
void suspend();
void resume();
void addControls(cocos2d::Node& parent, float centerY);
lan::FrameSound takeFrameSound();
void playFrameSound(lan::FrameSound cues);
}  // namespace sound
