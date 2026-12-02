// Classes/core/roles/enemies/noise_overgrowth/LogSlimeSmallRole.cpp
#include "core/roles/enemies/noise_overgrowth/LogSlimeSmallRole.h"

LogSlimeSmallRole::LogSlimeSmallRole(int maxHealth)
    : Enemy(RoleIdEnum::LOG_SLIME_S, "日志黏体（小）", maxHealth) {}

void LogSlimeSmallRole::rollIntent(BattleField&, int) {
    // 每回合都冲撞，没有变化，也不看回合数。
    setIntent(Intent::attack(TACKLE_DAMAGE));
}

std::string LogSlimeSmallRole::getSpritePath() const {
    // TODO: 日志黏体的立绘还没画，先借请求噪声团的图占位。
    return "characters/NoiseSwarm/portrait.png";
}

const char* LogSlimeSmallRole::getAnimationFile() const {
    return "characters/NoiseSwarm/sheets/animations.plist";
}
