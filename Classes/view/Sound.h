#pragma once

namespace cocos2d { class Node; }
namespace lan { struct FrameSound; }

namespace sound {
enum class MusicEnum : unsigned { TITLE, JOURNEY, MIRROR, BATTLE, TOWER, OPENING };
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
