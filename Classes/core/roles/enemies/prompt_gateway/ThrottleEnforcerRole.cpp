// Classes/core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.cpp
#include "core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.h"

ThrottleEnforcerRole::ThrottleEnforcerRole(int maxHealth)
    : Enemy(RoleIdEnum::THROTTLE_ENFORCER, "限流执行器", maxHealth) {}

// 先递增 phaseTurn 再减一取模，使首次出招落在第 0 拍。读档时要延续已有计数，不能每次恢复都从限制出牌开始。
void ThrottleEnforcerRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1) : Intent::attack(ATTACK));
}

std::string ThrottleEnforcerRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/ThrottleEnforcer/portrait.png";
}

const char* ThrottleEnforcerRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/ThrottleEnforcer/sheets/animations.plist";
}

std::vector<int> ThrottleEnforcerRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool ThrottleEnforcerRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
