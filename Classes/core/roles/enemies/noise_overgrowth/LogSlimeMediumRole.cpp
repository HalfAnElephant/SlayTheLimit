// Classes/core/roles/enemies/noise_overgrowth/LogSlimeMediumRole.cpp
#include "core/roles/enemies/noise_overgrowth/LogSlimeMediumRole.h"

LogSlimeMediumRole::LogSlimeMediumRole(int maxHealth)
    : Enemy(RoleIdEnum::LOG_SLIME_M, "日志黏体（中）", maxHealth) {}

void LogSlimeMediumRole::rollIntent(BattleField& field, int) {
    // 第 1 回合固定黏糊射击。
    if (field.turn == 1) {
        consecutivePounces = 0;
        setIntent(Intent::addCards(CardIdEnum::SLIME, GOOP_CARDS));
        return;
    }
    // 第 2 回合必为戳刺扑击。
    if (field.turn == 2) {
        consecutivePounces = 1;
        setIntent(Intent::attack(POUNCE_DAMAGE));
        return;
    }
    // 已经连用两次戳刺，这一回合必须换黏糊射击。
    if (consecutivePounces >= 2) {
        consecutivePounces = 0;
        setIntent(Intent::addCards(CardIdEnum::SLIME, GOOP_CARDS));
        return;
    }
    // 其余情况等概率二选一。
    if (nextRandom(field, 2) == 0) {
        consecutivePounces = 0;
        setIntent(Intent::addCards(CardIdEnum::SLIME, GOOP_CARDS));
    } else {
        ++consecutivePounces;
        setIntent(Intent::attack(POUNCE_DAMAGE));
    }
}

std::string LogSlimeMediumRole::getSpritePath() const {
    // TODO: 日志黏体的立绘还没画，先借请求噪声团的图占位。
    return "characters/NoiseSwarm/portrait.png";
}

const char* LogSlimeMediumRole::getAnimationFile() const {
    return "characters/NoiseSwarm/sheets/animations.plist";
}
