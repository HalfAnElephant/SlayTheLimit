// Classes/core/roles/enemies/root_kernel/TheLimitRole.cpp
#include "core/roles/enemies/root_kernel/TheLimitRole.h"

TheLimitRole::TheLimitRole(int maxHealth)
    : Enemy(RoleIdEnum::THE_LIMIT, "限界塔", maxHealth) {}

// 在执行前记录这轮是否应计时。眩晕跳过行动时不能照常推进倒计时，否则会少给玩家一个应对回合。
void TheLimitRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    if (phase == 1) {
        // 压力 7：攻击 17 且下回合扣 1 算力。
        setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1)
                            : Intent::pressure(7, PRESSURE_ATTACK));
    } else if (phase == 2) {
        // 压力 3：复制上一张牌；压力 5：污染 3 张伤口。
        setIntent(beat == 0 ? Intent::pressure(3, 1) : Intent::pressure(5, 3));
    } else {
        // 压力 4：立即终止运行。
        setIntent(countdown == 0 ? Intent::pressure(4, 0)
                                 : Intent::attackMulti(MULTI_DAMAGE, MULTI_HITS));
    }
}

void TheLimitRole::onHealthLost() {
    if (!isAlive()) return;
    // 按额度三等分：≤2/3 进阶段二，≤1/3 进阶段三。
    const int next = getHealth() * 3 <= getMaxHealth()        ? 3
                     : getHealth() * 3 <= getMaxHealth() * 2  ? 2
                                                              : 1;
    if (next <= phase) return;
    phase = next;
    phaseTurn = 0;
    if (phase == 3) countdown = ROOT_TURNS;
    setIntent(Intent::stun());
}

void TheLimitRole::takeTurn(BattleField& field) {
    // 眩晕那一下不算「有效行动」，不消耗倒计时。
    const bool counted = countdown > 0 && getCurrentIntent().getKind() != Intent::IntentTypeEnum::STUN;
    Enemy::takeTurn(field);
    if (isAlive() && counted) --countdown;
}

std::string TheLimitRole::getSpritePath() const {
    return "characters/enemies/root_kernel/TheLimit/portrait.png";
}

const char* TheLimitRole::getAnimationFile() const {
    return "characters/enemies/root_kernel/TheLimit/sheets/animations.plist";
}

std::vector<int> TheLimitRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {phase, phaseTurn, countdown, -1};
}

bool TheLimitRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] < 1 || state[0] > 3 || state[1] < 0 ||
        state[1] > 1000000 || state[3] < -1 || state[3] > 4)
        return false;
    // 只有阶段三才有倒计时，前两个阶段的倒计时固定是 -1。
    const int limit = state[0] == 3 ? ROOT_TURNS : -1;
    if (state[2] < (limit < 0 ? -1 : 0) || state[2] > limit) return false;
    phase = state[0];
    phaseTurn = state[1];
    countdown = state[2];
    return true;
}

std::string TheLimitRole::describeMechanic() const {
    std::string text = "阶段 " + std::to_string(phase);
    if (countdown >= 0) text += " · " + std::to_string(countdown) + " 回合后终止";
    return text;
}
