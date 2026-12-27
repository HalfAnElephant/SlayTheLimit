// Classes/core/roles/enemies/context_archive/MemoryJudgeRole.cpp
#include "core/roles/enemies/context_archive/MemoryJudgeRole.h"

#include <algorithm>

MemoryJudgeRole::MemoryJudgeRole(int maxHealth)
    : Enemy(RoleIdEnum::MEMORY_JUDGE, "记忆审判官", maxHealth) {}

// 先用 baseCard 归一化编号，再与上次记录比较。若先覆盖 previousCard，每张牌都会被误判为重复。
void MemoryJudgeRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    // 压力 2：封存抽牌堆顶 2 张一回合。
    setIntent(beat == 0 ? Intent::pressure(2, SEAL_CARDS) : Intent::attack(ATTACK));
}

void MemoryJudgeRole::onCardPlayed(CardIdEnum card, BasePlayerRole& who) {
    const int type = static_cast<int>(getCard(card).type);
    const int id = static_cast<int>(baseCard(card));
    if (type != previousType && previousType != -1) clearBlock();
    if (id == previousCard) {
        repeats = std::min(MAX_REPEATS, repeats + 1);
        dealDamage(who, COUNTER_DAMAGE);
        if (isAlive()) addBlock(BLOCK_PER_REPEAT * repeats);
    } else {
        repeats = 0;
    }
    if (isAlive() && getCard(card).type == CardTypeEnum::SKILL && ++skillCount == SKILLS_PER_BLOCK) {
        skillCount = 0;
        addBlock(SKILL_BLOCK);
    }
    previousType = type;
    previousCard = id;
}

std::string MemoryJudgeRole::getSpritePath() const {
    return "characters/enemies/context_archive/MemoryJudge/portrait.png";
}

const char* MemoryJudgeRole::getAnimationFile() const {
    return "characters/enemies/context_archive/MemoryJudge/sheets/animations.plist";
}

std::vector<int> MemoryJudgeRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    // 只有出过牌以后才带后 3 个 int（上一张牌、技能计数、重复次数）。
    std::vector<int> result{1, phaseTurn, -1, previousType};
    if (previousCard >= 0) result.insert(result.end(), {previousCard, skillCount, repeats});
    return result;
}

bool MemoryJudgeRole::restoreAIState(const std::vector<int>& state) {
    if ((state.size() != 4 && state.size() != 7) || state[0] != 1 || state[1] < 0 ||
        state[1] > 1000000 || state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    if (state.size() == 7) {
        if (state[4] < 0 || state[5] < 0 || state[5] > 1 || state[6] < 0 || state[6] > 4)
            return false;
        try {
            if (static_cast<int>(getCard(static_cast<CardIdEnum>(state[4])).type) != state[3])
                return false;
        } catch (...) {
            return false;
        }
    }
    phaseTurn = state[1];
    previousType = state[3];
    previousCard = state.size() == 7 ? state[4] : -1;
    skillCount = state.size() == 7 ? state[5] : 0;
    repeats = state.size() == 7 ? state[6] : 0;
    return true;
}

std::string MemoryJudgeRole::describeMechanic() const {
    return "每 2 张技能获得 6 缓存。同一指令连用会反击并强化防御，换类型破防";
}
