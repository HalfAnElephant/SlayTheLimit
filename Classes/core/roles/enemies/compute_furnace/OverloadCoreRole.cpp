// Classes/core/roles/enemies/compute_furnace/OverloadCoreRole.cpp
#include "core/roles/enemies/compute_furnace/OverloadCoreRole.h"

OverloadCoreRole::OverloadCoreRole(int maxHealth)
    : Enemy(RoleIdEnum::OVERLOAD_CORE, "过载核心", maxHealth) {}

// 选招只提供攻击基础值，力量由伤害流程统一处理。这里再把层数加进 ATTACK 会有重复计算的风险。
void OverloadCoreRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    setIntent(beat == 0 ? Intent::buffSelf(BuffTypeEnum::STRENGTH, STRENGTH)
                        : Intent::attack(ATTACK));
}

std::string OverloadCoreRole::getSpritePath() const {
    return "characters/enemies/compute_furnace/OverloadCore/portrait.png";
}

const char* OverloadCoreRole::getAnimationFile() const {
    return "characters/enemies/compute_furnace/OverloadCore/sheets/animations.plist";
}

std::vector<int> OverloadCoreRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool OverloadCoreRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
