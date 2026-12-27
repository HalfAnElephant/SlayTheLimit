// Classes/core/roles/enemies/compute_furnace/ComputePlundererRole.cpp
#include "core/roles/enemies/compute_furnace/ComputePlundererRole.h"

ComputePlundererRole::ComputePlundererRole(int maxHealth)
    : Enemy(RoleIdEnum::COMPUTE_PLUNDERER, "算力掠夺者", maxHealth) {}

// 操作码 0 和 7 交给 Intent 统一解释，选招时不提前扣算力，否则预告与执行会各扣一次。
void ComputePlundererRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    // 压力 0：下回合扣除 1 算力；压力 7：攻击 14 且下回合扣除 1 算力。
    setIntent(beat == 0 ? Intent::pressure(0, 1) : Intent::pressure(7, ATTACK));
}

std::string ComputePlundererRole::getSpritePath() const {
    return "characters/enemies/compute_furnace/ComputePlunderer/portrait.png";
}

const char* ComputePlundererRole::getAnimationFile() const {
    return "characters/enemies/compute_furnace/ComputePlunderer/sheets/animations.plist";
}

std::vector<int> ComputePlundererRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool ComputePlundererRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
