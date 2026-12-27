// Classes/core/roles/enemies/prompt_gateway/RogueAgentRole.cpp
#include "core/roles/enemies/prompt_gateway/RogueAgentRole.h"

RogueAgentRole::RogueAgentRole(int maxHealth)
    : Enemy(RoleIdEnum::ROGUE_AGENT, "代理叛乱者", maxHealth) {}

// 在 Enemy::takeTurn 前记录随从数，让本轮新增的单位不能追溯影响本轮加成。显式限定基类调用也避免递归进入自己。
void RogueAgentRole::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    // 场上只剩自己时先召一只小型代理，之后每轮攻击。
    if (field.getEnemyCount() == 1)
        setIntent(Intent::summon(MonsterIdEnum::MINI_AGENT));
    else
        setIntent(Intent::attack(ATTACK));
}

void RogueAgentRole::takeTurn(BattleField& field) {
    // 先按出手瞬间的存活随从决定强化，新补位的小型代理下一轮才生效。
    const bool reinforce = getCurrentIntent().getKind() == Intent::IntentTypeEnum::ATTACK;
    const int assistants = reinforce ? field.liveAssistants() : 0;
    Enemy::takeTurn(field);
    if (reinforce && isAlive() && field.getPlayer().isAlive()) {
        if (assistants > 0) addBlock(BLOCK);
        if (assistants < MAX_ASSISTANTS) field.summon(MonsterIdEnum::MINI_AGENT);
    }
}

std::string RogueAgentRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/RogueAgent/portrait.png";
}

const char* RogueAgentRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/RogueAgent/sheets/animations.plist";
}

std::vector<int> RogueAgentRole::getAIState() const {
    // 沿用拆分前的存档格式：{阶段, 阶段回合, 倒计时, 上一张牌类型}。
    return {1, phaseTurn, -1, -1};
}

bool RogueAgentRole::restoreAIState(const std::vector<int>& state) {
    if (state.size() != 4 || state[0] != 1 || state[1] < 0 || state[1] > 1000000 ||
        state[2] != -1 || state[3] < -1 || state[3] > 4)
        return false;
    phaseTurn = state[1];
    return true;
}

std::string RogueAgentRole::describeMechanic() const {
    return "每轮补充一名小型代理，最多两名。出手前仍有代理则获得 4 缓存";
}
