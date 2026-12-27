// Classes/core/roles/enemies/context_archive/CuratorRole.cpp
#include "core/roles/enemies/context_archive/CuratorRole.h"

CuratorRole::CuratorRole(int maxHealth)
    : Enemy(RoleIdEnum::CURATOR, "档案馆主", maxHealth) {}

// 同一节拍在两个阶段有不同含义。保存状态时只记全局回合不足以还原阶段切换的位置。
void CuratorRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    if (beat == 0) {
        // 压力 5：往抽牌堆洗入伤口。
        setIntent(Intent::pressure(5, phase == 1 ? POLLUTE_PHASE_ONE : POLLUTE_PHASE_TWO));
    } else if (beat == 1) {
        // 压力 2：封存抽牌堆顶若干张一回合。
        setIntent(Intent::pressure(2, phase));
    } else {
        // 阶段一打人，阶段二改成复制玩家上一张牌。
        setIntent(phase == 1 ? Intent::attack(ATTACK) : Intent::pressure(3, 1));
    }
}

void CuratorRole::onHealthLost() {
    if (!isAlive()) return;
    const int next = getHealth() * 2 <= getMaxHealth() ? 2 : 1;
    if (next <= phase) return;
    phase = next;
    phaseTurn = 0;
    // 转阶段时把身上的负面状态一次清干净，防止玩家靠虚弱/易伤把二阶段压死。
    removeBuff(BuffTypeEnum::WEAK);
    removeBuff(BuffTypeEnum::VULNERABLE);
    removeBuff(BuffTypeEnum::POISON);
    setIntent(Intent::stun());
}

std::string CuratorRole::getSpritePath() const {
    return "characters/enemies/context_archive/Curator/portrait.png";
}

const char* CuratorRole::getAnimationFile() const {
    return "characters/enemies/context_archive/Curator/sheets/animations.plist";
}

std::vector<int> CuratorRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {phase, phaseTurn, -1, -1};
}

bool CuratorRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] < 1 || state[0] > 2 || state[1] < 0 ||
        state[1] > 1000000 || state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phase = state[0];
    phaseTurn = state[1];
    return true;
}

std::string CuratorRole::describeMechanic() const {
    return "阶段 " + std::to_string(phase);
}
