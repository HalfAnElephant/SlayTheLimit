// Classes/core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.cpp
#include "core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.h"

ConcurrentSchedulerRole::ConcurrentSchedulerRole(int maxHealth)
    : Enemy(RoleIdEnum::CONCURRENT_SCHEDULER, "并发调度器", maxHealth) {}

// MULTI_DAMAGE 与 MULTI_HITS 分开传递，才能逐段应用受击规则。直接相乘会丢失命中次数。
void ConcurrentSchedulerRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::ENTANGLE, 1)
                        : Intent::attackMulti(MULTI_DAMAGE, MULTI_HITS));
}

std::string ConcurrentSchedulerRole::getSpritePath() const {
    return "characters/enemies/compute_furnace/ConcurrentScheduler/portrait.png";
}

const char* ConcurrentSchedulerRole::getAnimationFile() const {
    return "characters/enemies/compute_furnace/ConcurrentScheduler/sheets/animations.plist";
}

std::vector<int> ConcurrentSchedulerRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool ConcurrentSchedulerRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}
