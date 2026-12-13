#include "core/roles/enemies/ChapterEnemy.h"
#include <algorithm>
#include <stdexcept>

namespace {
int healthFor(RoleIdEnum id) {
    switch (id) {
        case RoleIdEnum::GATEKEEPER: return 150;
        case RoleIdEnum::MINI_AGENT: return 12;
        case RoleIdEnum::ROGUE_AGENT: return 95;
        case RoleIdEnum::THROTTLE_ENFORCER: return 42;
        case RoleIdEnum::CURATOR: return 210;
        case RoleIdEnum::MEMORY_JUDGE: return 110;
        case RoleIdEnum::CONTEXT_DEVOURER: return 52;
        case RoleIdEnum::HALLUCINATION_ECHO: return 48;
        case RoleIdEnum::SAFETY_REVIEWER: return 55;
        case RoleIdEnum::QUOTA_AUDITOR: return 210;
        case RoleIdEnum::COMPUTE_PLUNDERER: return 125;
        case RoleIdEnum::ISOLATED_AGENT: return 45;
        case RoleIdEnum::CONCURRENT_SCHEDULER: return 60;
        case RoleIdEnum::OVERLOAD_CORE: return 65;
        case RoleIdEnum::THE_LIMIT: return 285;
        default: throw std::invalid_argument("unknown chapter enemy");
    }
}

std::string artBase(RoleIdEnum id) {
    switch (id) {
        case RoleIdEnum::GATEKEEPER: return "characters/enemies/GATEKEEPER";
        case RoleIdEnum::MINI_AGENT: return "characters/enemies/MINI_AGENT";
        case RoleIdEnum::ROGUE_AGENT: return "characters/enemies/ROGUE_AGENT";
        case RoleIdEnum::THROTTLE_ENFORCER: return "characters/enemies/THROTTLE_ENFORCER";
        case RoleIdEnum::CURATOR: return "characters/enemies/CURATOR";
        case RoleIdEnum::MEMORY_JUDGE: return "characters/enemies/MEMORY_JUDGE";
        case RoleIdEnum::CONTEXT_DEVOURER: return "characters/enemies/CONTEXT_DEVOURER";
        case RoleIdEnum::HALLUCINATION_ECHO: return "characters/enemies/HALLUCINATION_ECHO";
        case RoleIdEnum::SAFETY_REVIEWER: return "characters/enemies/SAFETY_REVIEWER";
        case RoleIdEnum::QUOTA_AUDITOR: return "characters/enemies/QUOTA_AUDITOR";
        case RoleIdEnum::COMPUTE_PLUNDERER: return "characters/enemies/COMPUTE_PLUNDERER";
        case RoleIdEnum::ISOLATED_AGENT: return "characters/enemies/ISOLATED_AGENT";
        case RoleIdEnum::CONCURRENT_SCHEDULER: return "characters/enemies/CONCURRENT_SCHEDULER";
        case RoleIdEnum::OVERLOAD_CORE: return "characters/enemies/OVERLOAD_CORE";
        case RoleIdEnum::THE_LIMIT: return "characters/enemies/THE_LIMIT";
        default: return "";
    }
}
}

ChapterEnemy::ChapterEnemy(RoleIdEnum id)
    : Enemy(id, getMonsterInfo(static_cast<MonsterIdEnum>(id)).name, healthFor(id)),
      animationFile(artBase(id) + "/sheets/animations.plist") {}

std::string ChapterEnemy::getSpritePath() const {
    return artBase(getId()) + ".png";
}

std::vector<int> ChapterEnemy::getAIState() const {
    std::vector<int> result{phase,phaseTurn,countdown,previousType};
    if (previousCard>=0) result.insert(result.end(),{previousCard,skillCount,repeats});
    return result;
}

bool ChapterEnemy::restoreAIState(const std::vector<int>& state) {
    if ((state.size()!=4 && state.size()!=7) || state[0]<1 || state[1]<0 ||
        state[1]>1000000 || state[3]<-1 || state[3]>4) return false;
    const bool audit=getId()==RoleIdEnum::QUOTA_AUDITOR;
    const bool root=getId()==RoleIdEnum::THE_LIMIT;
    const bool twoPhase=audit || getId()==RoleIdEnum::GATEKEEPER || getId()==RoleIdEnum::CURATOR;
    if (state[0]>(root ? 3 : twoPhase ? 2 : 1)) return false;
    const int limit=audit && state[0]==2 ? AUDIT_TURNS : root && state[0]==3 ? ROOT_TURNS : -1;
    if (state[2]<(limit<0 ? -1:0) || state[2]>limit) return false;
    if (state.size()==7) {
        if (getId()!=RoleIdEnum::MEMORY_JUDGE || state[4]<0 || state[5]<0 ||
            state[5]>1 || state[6]<0 || state[6]>4) return false;
        try {
            if (static_cast<int>(getCard(static_cast<CardIdEnum>(state[4])).type)!=state[3]) return false;
        } catch (...) { return false; }
    }
    phase=state[0]; phaseTurn=state[1]; countdown=state[2]; previousType=state[3];
    previousCard=state.size()==7 ? state[4]:-1;
    skillCount=state.size()==7 ? state[5]:0;
    repeats=state.size()==7 ? state[6]:0;
    return true;
}

void ChapterEnemy::onHealthLost() {
    if (!isAlive()) return;
    int next = 1;
    if (getId() == RoleIdEnum::THE_LIMIT) next = getHealth() * 3 <= getMaxHealth() ? 3 : getHealth() * 3 <= getMaxHealth() * 2 ? 2 : 1;
    else if (getId() == RoleIdEnum::GATEKEEPER || getId() == RoleIdEnum::CURATOR || getId() == RoleIdEnum::QUOTA_AUDITOR)
        next = getHealth() * 2 <= getMaxHealth() ? 2 : 1;
    if (next <= phase) return;
    phase = next; phaseTurn = 0;
    if (getId() == RoleIdEnum::CURATOR) {
        removeBuff(BuffTypeEnum::WEAK); removeBuff(BuffTypeEnum::VULNERABLE); removeBuff(BuffTypeEnum::POISON);
    }
    if (getId() == RoleIdEnum::QUOTA_AUDITOR) countdown = AUDIT_TURNS;
    if (getId() == RoleIdEnum::THE_LIMIT && phase == 3) countdown = ROOT_TURNS;
    setIntent(Intent::stun());
}

void ChapterEnemy::rollIntent(BattleField& field, int slot) {
    ++phaseTurn;
    const int beat = (phaseTurn - 1) % 3;
    switch (getId()) {
        case RoleIdEnum::GATEKEEPER:
            if (phase == 1) setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1) : Intent::attack(10));
            else setIntent(beat == 0 ? Intent::attackAndDebuff(12, BuffTypeEnum::ENTANGLE, 1) : Intent::attackMulti(6, 2));
            break;
        case RoleIdEnum::THROTTLE_ENFORCER:
            setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1) : Intent::attack(8)); break;
        case RoleIdEnum::MINI_AGENT:
            setIntent(Intent::attack(3));
            break;
        case RoleIdEnum::ROGUE_AGENT:
            if (field.getEnemyCount()==1) setIntent(Intent::summon(MonsterIdEnum::MINI_AGENT));
            else setIntent(Intent::attack(8));
            break;
        case RoleIdEnum::CONTEXT_DEVOURER:
            setIntent(beat == 0 ? Intent::pressure(1, 2) : Intent::attack(11)); break;
        case RoleIdEnum::HALLUCINATION_ECHO:
            setIntent(beat == 0 ? Intent::pressure(3, 1) : Intent::attack(9)); break;
        case RoleIdEnum::SAFETY_REVIEWER:
            setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::WEAK, 2) : Intent::attackAndBlock(10, 7)); break;
        case RoleIdEnum::MEMORY_JUDGE:
            setIntent(beat == 0 ? Intent::pressure(2, 2) : Intent::attack(14)); break;
        case RoleIdEnum::CURATOR:
            if (beat == 0) setIntent(Intent::pressure(5, phase == 1 ? 2 : 3));
            else if (beat == 1) setIntent(Intent::pressure(2, phase));
            else setIntent(phase == 1 ? Intent::attack(16) : Intent::pressure(3, 1));
            break;
        case RoleIdEnum::ISOLATED_AGENT:
            setIntent(Intent::attack(10)); break;
        case RoleIdEnum::CONCURRENT_SCHEDULER:
            setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::ENTANGLE, 1) : Intent::attackMulti(5, 2)); break;
        case RoleIdEnum::OVERLOAD_CORE:
            setIntent(beat == 0 ? Intent::buffSelf(BuffTypeEnum::STRENGTH, 3) : Intent::attack(12)); break;
        case RoleIdEnum::COMPUTE_PLUNDERER:
            setIntent(beat == 0 ? Intent::pressure(0, 1) : Intent::pressure(7, 14)); break;
        case RoleIdEnum::QUOTA_AUDITOR:
            if (countdown == 0) setIntent(Intent::pressure(4, 0));
            else setIntent(beat == 0 ? Intent::pressure(0, 1) : Intent::attack(phase == 1 ? 16 : 19));
            break;
        case RoleIdEnum::THE_LIMIT:
            if (phase == 1) setIntent(beat == 0 ? Intent::debuffPlayers(BuffTypeEnum::DAZE, 1) : Intent::pressure(7, 17));
            else if (phase == 2) setIntent(beat == 0 ? Intent::pressure(3, 1) : Intent::pressure(5, 3));
            else setIntent(countdown == 0 ? Intent::pressure(4, 0) : Intent::attackMulti(8, 3));
            break;
        default: setIntent(Intent::defend(5, slot)); break;
    }
}

void ChapterEnemy::takeTurn(BattleField& field) {
    const bool counted = countdown > 0 && getCurrentIntent().getKind() != Intent::IntentTypeEnum::STUN;
    // 先按出手瞬间的存活随从决定强化，新补位的小型代理下一轮才生效。
    const bool reinforce=getId()==RoleIdEnum::ROGUE_AGENT &&
        getCurrentIntent().getKind()==Intent::IntentTypeEnum::ATTACK;
    const int assistants=reinforce ? field.liveAssistants() : 0;
    Enemy::takeTurn(field);
    if (reinforce && isAlive() && field.getPlayer().isAlive()) {
        if (assistants>0) addBlock(4);
        if (assistants<2) field.summon(MonsterIdEnum::MINI_AGENT);
    }
    if (isAlive() && counted) --countdown;
    if (isAlive() && getId() == RoleIdEnum::QUOTA_AUDITOR && field.getCardsPlayedThisTurn(field.getPlayer()) >= 4)
        field.getPlayer().addBuff(BuffTypeEnum::ENTANGLE, 1, this, true);

}

void ChapterEnemy::onDeath(BattleField& field) {
    if (getId() == RoleIdEnum::ISOLATED_AGENT && field.getDiscardPile()) field.getDiscardPile()->push_back(CardIdEnum::DIZZY);
}

std::string ChapterEnemy::describeMechanic() const {
    std::string text;
    if (getId() == RoleIdEnum::GATEKEEPER || getId() == RoleIdEnum::CURATOR ||
        getId() == RoleIdEnum::QUOTA_AUDITOR || getId() == RoleIdEnum::THE_LIMIT)
        text = "阶段 " + std::to_string(phase);
    if (countdown >= 0) text += " · " + std::to_string(countdown) + " 回合后终止";
    if (getId() == RoleIdEnum::MEMORY_JUDGE) text += "每 2 张技能获得 6 缓存。同一指令连用会反击并强化防御，换类型破防";
    if (getId() == RoleIdEnum::ISOLATED_AGENT) text += "亡语：洗入 1 张晕眩";
    if (getId() == RoleIdEnum::ROGUE_AGENT) text += "每轮补充一名小型代理，最多两名。出手前仍有代理则获得 4 缓存";
    if (getId() == RoleIdEnum::QUOTA_AUDITOR) text += " · 每回合打出 4 张或更多牌：下回合攻击 +1 费";
    return text;
}

void ChapterEnemy::onCardPlayed(CardIdEnum card, BasePlayerRole& who) {
    if (getId() == RoleIdEnum::MEMORY_JUDGE) {
        const int type = static_cast<int>(getCard(card).type);
        const int id=static_cast<int>(baseCard(card));
        if (type!=previousType && previousType!=-1) clearBlock();
        if (id==previousCard) {
            repeats=std::min(4,repeats+1);
            dealDamage(who,6);
            if (isAlive()) addBlock(3*repeats);
        } else repeats=0;
        if (isAlive() && getCard(card).type==CardTypeEnum::SKILL && ++skillCount==2) {
            skillCount=0;
            addBlock(6);
        }
        previousType=type;
        previousCard=id;
    }
}
