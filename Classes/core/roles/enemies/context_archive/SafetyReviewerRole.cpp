// Classes/core/roles/enemies/context_archive/SafetyReviewerRole.cpp
#include "core/roles/enemies/context_archive/SafetyReviewerRole.h"

SafetyReviewerRole::SafetyReviewerRole(int maxHealth)
    : Enemy(RoleIdEnum::SAFETY_REVIEWER, "安全审查员", maxHealth) {}

// attackAndBlock 把进攻和防守打包成同一意图，连续调用两次 setIntent 只会留下最后一招。
void SafetyReviewerRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::WEAK, 2)
                        : Intent::attackAndBlock(ATTACK, BLOCK));
}

std::string SafetyReviewerRole::getSpritePath() const {
    return "characters/enemies/context_archive/SafetyReviewer/portrait.png";
}

const char* SafetyReviewerRole::getAnimationFile() const {
    return "characters/enemies/context_archive/SafetyReviewer/sheets/animations.plist";
}

std::vector<int> SafetyReviewerRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool SafetyReviewerRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
