// Classes/core/buffs/Buff.cpp
// 静态表回答状态叫什么、何时触发，实例回答还有几层、来源是谁。把触发条件和层数变化分开看，可以解释同类状态在不同角色上的独立表现。
#include "core/buffs/Buff.h"

#include <algorithm>
#include <stdexcept>

#include "core/roles/BaseRole.h"

namespace {

/** @brief buff 的规则表。
 *
 *  字段顺序：type, name, description, timing, decays, debuff,
 *            stacks, linkedToSource
 *  加新 buff 时在这里补一行，并且把 BuffTypeEnum 里对应的枚举值加进去。
 *
 *  decays 的取值理由：
 *    - 易伤 / 虚弱 / 中毒 是「有时限的状态」，每轮结束减一层；
 *    - 力量 / 敏捷 / 荆棘 是「永久成长」，整局都跟着角色，不减层；
 *    - 缩小 没有时限，跟着施加者的死活走，所以也不减层。
 */
const BuffInfo BUFF_TABLE[] = {
    {BuffTypeEnum::VULNERABLE, "易伤", "受到伤害 +50%，层数只延长持续时间",
     BuffTimingEnum::PASSIVE, true, true},
    {BuffTypeEnum::WEAK, "虚弱", "造成伤害 -25%，层数只延长持续时间",
     BuffTimingEnum::PASSIVE, true, true},
    {BuffTypeEnum::POISON, "中毒", "回合开始损失等同层数的生命，无视格挡",
     BuffTimingEnum::TURN_START, true, true},
    {BuffTypeEnum::STRENGTH, "力量", "造成的伤害 +N", BuffTimingEnum::PASSIVE,
     false, false},
    {BuffTypeEnum::DEXTERITY, "敏捷", "获得的格挡 +N", BuffTimingEnum::PASSIVE,
     false, false},
    {BuffTypeEnum::THORNS, "荆棘", "受到攻击时对攻击者造成 N 点伤害",
     BuffTimingEnum::PASSIVE, false, false},
    // 缩小：不叠加（stacks = false），施加者一死就失效（linkedToSource = true）。
    {BuffTypeEnum::SHRINK, "缩小", "造成伤害 -30%，施加者死亡后解除",
     BuffTimingEnum::PASSIVE, false, true, false, true},
    // 脆弱：和易伤/虚弱一样是「有时限的状态」，每轮结束减一层。
    {BuffTypeEnum::FRAIL, "脆弱", "获得的格挡 -25%，层数只延长持续时间",
     BuffTimingEnum::PASSIVE, true, true},
    // 滑溜：不按回合衰减，而是「用一次减一层」，所以 decays = false。
    {BuffTypeEnum::SLIPPERY, "滑溜", "接下来 X 次失去生命时只扣 1 点",
     BuffTimingEnum::PASSIVE, false, false},
    // 领地意识：回合结束时涨力量，所以 timing 是 TURN_END，且不随时间衰减。
    {BuffTypeEnum::TERRITORIAL, "领地意识", "自己回合结束时获得 N 点力量",
     BuffTimingEnum::TURN_END, false, false},
    // 人工制品：不是负面状态，也不按回合衰减，只在「被上 debuff」时消耗一层。
    // 拦截逻辑写在 BaseRole::addBuff 里，所以这里没有 trigger。
    {BuffTypeEnum::ARTIFACT, "人工制品", "抵消下一次施加在自己身上的负面状态",
     BuffTimingEnum::PASSIVE, false, false},
    // 紧缠：和缩小一样绑定施加者，但它是「每回合结束时掉血」，
    // 所以 timing 是 TURN_END、decays 为 false——它不随时间掉层，只跟施加者死活走。
    // 层数会累加：缠身每 2 回合上 3 层，缠得越久掉血越快。
    {BuffTypeEnum::CONSTRICT, "紧缠", "回合末失去等同层数的额度。吸血虫恢复实际吸取量，施加者死亡后解除",
     BuffTimingEnum::TURN_END, false, true, true, true},
    // 缠结：攻击牌 +1 费。和「紧缠」是两回事——紧缠是掉血，缠结是加费。
    // decays = true，层数就是剩余回合数。
    //
    // 为什么 1 层就能顶一个回合：敌人是在自己的行动阶段上缠结的，
    // 紧接着的 playerRole.decayBuffs() 里，Buff::decayAtTurnEnd 发现
    // 「stacks == freshStacks」（全是本轮新加的），这一轮不减层。
    // 于是缠结完整地活到玩家下一个回合，那个回合结束时才减掉。
    {BuffTypeEnum::ENTANGLE, "缠结", "攻击牌耗能 +1，持续 X 回合",
     BuffTimingEnum::PASSIVE, true, true},
    // 缓慢：层数直接就是百分点，打一张牌叠 10 层 = 伤害 +10%。
    //
    // 它不按回合衰减（decays = false），因为「本回合」的界定不在 buff 手里：
    // 遗留巨像在自己的 rollIntent 里 removeBuff 归零，出牌时由 onCardPlayed 加层。
    // 这样 buff 只是显示用的账本，倍率由巨像自己在 modifyIncomingDamage 里乘。
    //
    // 为什么不靠 decays 自动掉层：玩家一回合可能打 0 张也可能打 5 张，
    // 「每轮减一层」根本表达不了「归零」，只能由施加方重置。
    {BuffTypeEnum::SLOW, "缓慢", "本回合玩家每打出一张牌，受到的攻击伤害 +10%",
     BuffTimingEnum::PASSIVE, false, true},
    // 横冲直撞：协议巨兽阶段一的闸门。
    //
    // 它的层数不是「效果强度」，而是阶段切换的阈值——额度降到层数以下，
    // 巨兽就被击晕并进入阶段二。所以它不衰减（decays = false），
    // 也不是负面状态（debuff = false，人工制品不该挡它）。
    //
    // 判定写在 ProtocolBeastRole::onHealthLost 里，这个 buff 只负责把
    // 当前阈值显示出来，并让判定有一个统一的取值来源。
    {BuffTypeEnum::CRASH, "横冲直撞", "额度降到层数以下时被击晕，进入阶段二",
     BuffTimingEnum::PASSIVE, false, false},
    // 昏眩：本回合只能打出 1 张牌。协议巨兽阶段二的「野兽咆哮」用它。
    //
    // 层数 = 持续回合数，不是「允许打几张」。张数上限写死在
    // Battle::DAZE_CARD_LIMIT，否则「昏眩 2」会变成能打 2 张，
    // 层数越多反而越轻。
    //
    // decays = true：它只压一个回合，回合末由 decayBuffs 自然掉光。
    // 施加发生在敌方阶段，靠 addBuff 的 fresh 参数躲过当轮末那次减层，
    // 正好活到玩家的下一个回合。
    //
    // debuff = true：人工制品能挡掉它，和易伤、虚弱一致。
    {BuffTypeEnum::DAZE, "昏眩", "本回合只能打出 1 张牌",
     BuffTimingEnum::PASSIVE, true, true},
    {BuffTypeEnum::BUFFER, "缓冲", "抵消下一次额度损失",
     BuffTimingEnum::PASSIVE, false, false},
};

}  // namespace

const BuffInfo& getBuffInfo(BuffTypeEnum type) {
    // 表很小（目前 6 项），线性查找比建哈希表更简单也更省内存。
    for (const BuffInfo& info : BUFF_TABLE) {
        if (info.type == type) {
            return info;
        }
    }
    // 走到这里说明 BuffTypeEnum 加了值但表里忘了补，属于编程错误。
    throw std::invalid_argument("unknown buff type");
}

bool isDebuffBuff(BuffTypeEnum type) {
    return getBuffInfo(type).debuff;
}

Buff::Buff(BuffTypeEnum type, int stacks, BaseRole* source, bool fresh)
    : type(type), source(source) {
    addStacks(stacks, fresh);
}

void Buff::addStacks(int amount, bool fresh) {
    if (amount <= 0) {
        return;
    }
    const int previousStacks = stacks;
    if (!getBuffInfo(type).stacks) {
        stacks = 1;
    } else {
        stacks += std::min(amount, MAX_BUFF_STACKS - stacks);
    }
    if (fresh) {
        freshStacks += stacks - previousStacks;
    }
}

void Buff::decayAtTurnEnd() {
    if (stacks > freshStacks) {
        decay();
    }
    freshStacks = 0;
}

void Buff::trigger(BaseRole& owner) const {
    switch (type) {
        case BuffTypeEnum::POISON:
            // 中毒是最典型的 DOT：层数既是「还剩几回合」也是「每次扣多少血」。
            // 走 loseHealth 而不是 takeDamage，所以无视格挡、也不吃易伤。
            owner.loseHealth(stacks);
            return;

        case BuffTypeEnum::TERRITORIAL:
            // 回合结束时把层数换算成力量，永久累加。
            // 注意 tickBuffs 是拿 buffs 的拷贝在遍历，所以这里再 addBuff
            // 往容器里塞新元素是安全的。
            owner.addBuff(BuffTypeEnum::STRENGTH, stacks);
            return;

        case BuffTypeEnum::CONSTRICT:
            // 紧缠：回合结束时按层数掉血。
            // 和中毒一样走 loseHealth 而不是 takeDamage——紧缠无视格挡，也不吃易伤。
            // 两者的区别只有触发时机（中毒在回合开始，紧缠在回合结束），
            // 以及紧缠绑定施加者：吸血虫一死，这条状态立刻失效。
            if (source && source->getId()==RoleIdEnum::TOKEN_LEECH && source->isAlive()) {
                const int before=owner.getHealth();
                owner.loseHealth(stacks);
                source->heal(before-owner.getHealth());
            } else owner.loseHealth(stacks);
            return;

        case BuffTypeEnum::VULNERABLE:
        case BuffTypeEnum::WEAK:
        case BuffTypeEnum::STRENGTH:
        case BuffTypeEnum::DEXTERITY:
        case BuffTypeEnum::THORNS:
        case BuffTypeEnum::SHRINK:
        case BuffTypeEnum::FRAIL:
        case BuffTypeEnum::SLIPPERY:
        case BuffTypeEnum::ENTANGLE:
        case BuffTypeEnum::ARTIFACT:
        case BuffTypeEnum::SLOW:
        case BuffTypeEnum::CRASH:
        case BuffTypeEnum::DAZE:
        case BuffTypeEnum::BUFFER:
        case BuffTypeEnum::COUNT:
            // 查询式 buff：没有「到点了做点什么」这回事，
            // 它们的逻辑分别在 BaseRole 的伤害修正和格挡修正里。
            return;
    }
}
