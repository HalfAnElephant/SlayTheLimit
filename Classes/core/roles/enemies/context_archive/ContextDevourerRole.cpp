// Classes/core/roles/enemies/context_archive/ContextDevourerRole.cpp
#include "core/roles/enemies/context_archive/ContextDevourerRole.h"

ContextDevourerRole::ContextDevourerRole(int maxHealth)
    : Enemy(RoleIdEnum::CONTEXT_DEVOURER, "上下文吞噬者", maxHealth) {}

// DISCARD_TOP 表示计划影响的张数。等意图执行时才知道实际剩余多少牌，预告阶段无需持有牌堆迭代器。
void ContextDevourerRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    // 压力 1：弃置抽牌堆顶 2 张。
    setIntent(beat == 0 ? Intent::pressure(1, DISCARD_TOP) : Intent::attack(ATTACK));
}

std::string ContextDevourerRole::getSpritePath() const {
    return "characters/enemies/context_archive/ContextDevourer/portrait.png";
}

const char* ContextDevourerRole::getAnimationFile() const {
    return "characters/enemies/context_archive/ContextDevourer/sheets/animations.plist";
}

std::vector<int> ContextDevourerRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool ContextDevourerRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
