// Classes/core/roles/enemies/noise_overgrowth/LogSlimeSmallRole.cpp
#include "core/roles/enemies/noise_overgrowth/LogSlimeSmallRole.h"

LogSlimeSmallRole::LogSlimeSmallRole(int maxHealth)
    : Enemy(RoleIdEnum::LOG_SLIME_S, "日志黏体·小", maxHealth) {}

void LogSlimeSmallRole::rollIntent(BattleField&, int) {
    // 每回合都冲撞，没有变化，也不看回合数。
    setIntent(Intent::attack(TACKLE_DAMAGE));
}

std::string LogSlimeSmallRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/LogSlimeSmall/portrait.png";
}

const char* LogSlimeSmallRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/LogSlimeSmall/sheets/animations.plist";
}
