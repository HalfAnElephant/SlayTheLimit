// Classes/core/roles/enemies/prompt_gateway/GatekeeperRole.cpp
#include "core/roles/enemies/prompt_gateway/GatekeeperRole.h"

GatekeeperRole::GatekeeperRole(int maxHealth)
    : Enemy(RoleIdEnum::GATEKEEPER, "入口守门员", maxHealth) {}

// 先判断存活与阶段是否前进。一次伤害结算后仍在同一阶段时，重复触发切换会打断正常节拍。
void GatekeeperRole::rollIntent(BattleField& field, int slot) {
    // 三拍循环。转阶段会把 phaseTurn 清零，所以每个阶段都从第 0 拍重新起手。
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    if (phase == 1) {
        setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1)
                            : Intent::attack(ATTACK));
    } else {
        setIntent(beat == 0 ? Intent::attackAndDebuff(ENTANGLE_ATTACK, BuffTypeEnum::ENTANGLE,
                                                      ENTANGLE_STACKS)
                            : Intent::attackMulti(MULTI_DAMAGE, MULTI_HITS));
    }
}

void GatekeeperRole::onHealthLost() {
    if (!isAlive()) return;
    const int next = getHealth() * 2 <= getMaxHealth() ? 2 : 1;
    if (next <= phase) return;
    phase = next;
    phaseTurn = 0;
    setIntent(Intent::stun());
}

std::string GatekeeperRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/Gatekeeper/portrait.png";
}

const char* GatekeeperRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/Gatekeeper/sheets/animations.plist";
}

std::vector<int> GatekeeperRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {phase, phaseTurn, -1, -1};
}

bool GatekeeperRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] < 1 || state[0] > 2 || state[1] < 0 ||
        state[1] > 1000000 || state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phase = state[0];
    phaseTurn = state[1];
    return true;
}

std::string GatekeeperRole::describeMechanic() const {
    return "阶段 " + std::to_string(phase);
}
