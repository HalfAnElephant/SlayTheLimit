// Classes/core/roles/enemies/prompt_gateway/LogSlimeMediumRole.cpp
#include "core/roles/enemies/prompt_gateway/LogSlimeMediumRole.h"

LogSlimeMediumRole::LogSlimeMediumRole(int maxHealth)
    : Enemy(RoleIdEnum::LOG_SLIME_M, "日志黏体·中", maxHealth) {}

// consecutivePounces 记录相邻扑击次数，累计攻击总数无法表达中间是否被塞牌招式打断。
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
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/LogSlimeMedium/portrait.png";
}

const char* LogSlimeMediumRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/LogSlimeMedium/sheets/animations.plist";
}
