// Classes/core/roles/enemies/context_archive/HallucinationEchoRole.cpp
#include "core/roles/enemies/context_archive/HallucinationEchoRole.h"

HallucinationEchoRole::HallucinationEchoRole(int maxHealth)
    : Enemy(RoleIdEnum::HALLUCINATION_ECHO, "幻觉回声", maxHealth) {}

// 把操作 3 交给统一执行入口，可以在真正出手时读取战场信息，避免把预告时的战场状态当作最终结果。
void HallucinationEchoRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    // 压力 3：复制玩家上一张牌的基础伤害、缓存和状态。
    setIntent(beat == 0 ? Intent::pressure(3, 1) : Intent::attack(ATTACK));
}

std::string HallucinationEchoRole::getSpritePath() const {
    return "characters/enemies/context_archive/HallucinationEcho/portrait.png";
}

const char* HallucinationEchoRole::getAnimationFile() const {
    return "characters/enemies/context_archive/HallucinationEcho/sheets/animations.plist";
}

std::vector<int> HallucinationEchoRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool HallucinationEchoRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
