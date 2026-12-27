// Classes/core/roles/enemies/prompt_gateway/MiniAgentRole.cpp
#include "core/roles/enemies/prompt_gateway/MiniAgentRole.h"

MiniAgentRole::MiniAgentRole(int maxHealth)
    : Enemy(RoleIdEnum::MINI_AGENT, "小型代理", maxHealth) {}

// 出招固定仍递增 phaseTurn。这个值参与存档往返，不能仅凭当前招式没有分支就认为计数无用。
void MiniAgentRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    setIntent(Intent::attack(ATTACK));
}

std::string MiniAgentRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/MiniAgent/portrait.png";
}

const char* MiniAgentRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/MiniAgent/sheets/animations.plist";
}

std::vector<int> MiniAgentRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    // 爪牙没有阶段和倒计时，固定填 1 和 -1，旧存档才能继续读。
    return {1, phaseTurn, -1, -1};
}

bool MiniAgentRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
