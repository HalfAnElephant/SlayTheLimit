// Classes/core/roles/enemies/compute_furnace/IsolatedAgentRole.cpp
#include "core/roles/enemies/compute_furnace/IsolatedAgentRole.h"

IsolatedAgentRole::IsolatedAgentRole(int maxHealth)
    : Enemy(RoleIdEnum::ISOLATED_AGENT, "孤立代理", maxHealth) {}

// getDiscardPile 返回可空指针。先检查再写入，战场没有绑定弃牌堆时也能处理死亡。
void IsolatedAgentRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    setIntent(Intent::attack(ATTACK));
}

void IsolatedAgentRole::onDeath(BattleField& field) {
    if (field.getDiscardPile()) field.getDiscardPile()->push_back(CardIdEnum::DIZZY);
}

std::string IsolatedAgentRole::getSpritePath() const {
    return "characters/enemies/compute_furnace/IsolatedAgent/portrait.png";
}

const char* IsolatedAgentRole::getAnimationFile() const {
    return "characters/enemies/compute_furnace/IsolatedAgent/sheets/animations.plist";
}

std::vector<int> IsolatedAgentRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool IsolatedAgentRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}

std::string IsolatedAgentRole::describeMechanic() const {
    return "亡语：洗入 1 张晕眩";
}
