// Classes/core/roles/enemies/compute_furnace/QuotaAuditorRole.cpp
#include "core/roles/enemies/compute_furnace/QuotaAuditorRole.h"

QuotaAuditorRole::QuotaAuditorRole(int maxHealth)
    : Enemy(RoleIdEnum::QUOTA_AUDITOR, "配额审计官", maxHealth) {}

// 倒计时到零优先选择终止意图。若只按普通节奏推算下一招，就会错过这个边界。
void QuotaAuditorRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    if (countdown == 0) {
        // 压力 4：立即终止运行，绕过缓存和缓冲。
        setIntent(Intent::pressure(4, 0));
        return;
    }
    // 压力 0：下回合扣除 1 算力。
    setIntent(beat == 0 ? Intent::pressure(0, 1)
                        : Intent::attack(phase == 1 ? ATTACK_PHASE_ONE : ATTACK_PHASE_TWO));
}

void QuotaAuditorRole::onHealthLost() {
    if (!isAlive()) return;
    const int next = getHealth() * 2 <= getMaxHealth() ? 2 : 1;
    if (next <= phase) return;
    phase = next;
    phaseTurn = 0;
    countdown = AUDIT_TURNS;
    setIntent(Intent::stun());
}

void QuotaAuditorRole::takeTurn(BattleField& field) {
    // 眩晕那一下不算「有效行动」，不消耗倒计时。
    const bool counted = countdown > 0 && getCurrentIntent().getKind() != Intent::IntentTypeEnum::STUN;
    Enemy::takeTurn(field);
    if (isAlive() && counted) --countdown;
    for (auto player : field.getPlayers())
        if (isAlive() && player->isAlive() && field.getCardsPlayedThisTurn(*player) >= PUNISH_CARDS)
            player->addBuff(BuffTypeEnum::ENTANGLE, 1, this, true);
}

std::string QuotaAuditorRole::getSpritePath() const {
    return "characters/enemies/compute_furnace/QuotaAuditor/portrait.png";
}

const char* QuotaAuditorRole::getAnimationFile() const {
    return "characters/enemies/compute_furnace/QuotaAuditor/sheets/animations.plist";
}

std::vector<int> QuotaAuditorRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {phase, phaseTurn, countdown, -1};
}

bool QuotaAuditorRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] < 1 || state[0] > 2 || state[1] < 0 ||
        state[1] > 1000000 || state[3] < -1 || state[3] > 4)
        return false;
    // 只有阶段二才有倒计时，阶段一的倒计时固定是 -1。
    const int limit = state[0] == 2 ? AUDIT_TURNS : -1;
    if (state[2] < (limit < 0 ? -1 : 0) || state[2] > limit) return false;
    phase = state[0];
    phaseTurn = state[1];
    countdown = state[2];
    return true;
}

std::string QuotaAuditorRole::describeMechanic() const {
    std::string text = "阶段 " + std::to_string(phase);
    if (countdown >= 0) text += " · " + std::to_string(countdown) + " 回合后终止";
    text += " · 每回合打出 4 张或更多牌：下回合攻击 +1 费";
    return text;
}
