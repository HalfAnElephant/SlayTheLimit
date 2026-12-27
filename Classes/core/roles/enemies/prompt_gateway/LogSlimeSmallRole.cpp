// Classes/core/roles/enemies/prompt_gateway/LogSlimeSmallRole.cpp
#include "core/roles/enemies/prompt_gateway/LogSlimeSmallRole.h"

LogSlimeSmallRole::LogSlimeSmallRole(int maxHealth)
    : Enemy(RoleIdEnum::LOG_SLIME_S, "日志黏体·小", maxHealth) {}

// 实现省略两个形参名，保留参数类型即可覆盖虚函数。删除参数会改变函数签名，无法实现基类约定。
void LogSlimeSmallRole::rollIntent(BattleField&, int) {
    // 每回合都冲撞，没有变化，也不看回合数。
    setIntent(Intent::attack(TACKLE_DAMAGE));
}

std::string LogSlimeSmallRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/LogSlimeSmall/portrait.png";
}

const char* LogSlimeSmallRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/LogSlimeSmall/sheets/animations.plist";
}
