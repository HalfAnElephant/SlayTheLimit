#pragma once

#include "core/battle/Battle.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace card_cases {

inline void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

inline int count(const std::vector<CardIdEnum>& pile, CardIdEnum wanted) {
    return static_cast<int>(std::count(pile.begin(), pile.end(), wanted));
}

// 每条用例持有自己的 Battle，固定种子与基础牌组让断言可以复现。公开 battle 便于测试直接观察真实结算结果，避免夹具重写战斗规则。
class Fixture {
public:
    Battle battle;
    explicit Fixture(RoleIdEnum role, RoleIdEnum enemy = RoleIdEnum::PROTOCOL_BEAST,
                     std::uint32_t seed = 137)
        : battle(enemy, std::vector<CardIdEnum>(30, CardIdEnum::WOUND),
                 createRole(role)->getMaxHealth(), seed, role) {
        battle.getPlayer().gainEnergy(100);
    }
    Fixture(RoleIdEnum role, EncounterIdEnum encounter, std::uint32_t seed = 137)
        : battle(encounter, std::vector<CardIdEnum>(30, CardIdEnum::WOUND),
                 createRole(role)->getMaxHealth(), seed, role) {
        battle.getPlayer().gainEnergy(100);
    }
    std::size_t add(CardIdEnum id) {
        check(battle.getHand().size() < Battle::MAX_HAND_SIZE, "fixture has no free hand slot");
        const auto index = battle.getHand().size();
        battle.addCard(id, CardZoneEnum::HAND);
        return index;
    }
    void play(CardIdEnum id, int choice = -1, int target = 0, int refund = 0,
              int committedCards = 1) {
        const auto index = add(id);
        const int energy = battle.getPlayer().getEnergy();
        const int cost = battle.getCardCost(index);
        const int played = battle.getCardsPlayedTotal();
        check(battle.tryPlayCard(index, target, choice), std::string("card cannot be played: ") + getCard(id).name);
        check(battle.getPlayer().getEnergy() == energy - cost + refund,
              std::string("actual paid energy differs: ") + getCard(id).name);
        check(battle.getCardsPlayedTotal() == played + committedCards,
              std::string("card was counted an incorrect number of times: ") + getCard(id).name);
    }
    void energy(int amount) {
        check(battle.getPlayer().spendEnergy(battle.getPlayer().getEnergy()), "fixture energy reset failed");
        battle.getPlayer().gainEnergy(amount);
    }
};

// 一行预期数据把职业、编号、名称和费用相关联。通过统一断言逐条检查，能发现卡表顺序变化造成的编号错配。
class Spec {
public:
    CardIdEnum id;
    RoleIdEnum role;
    const char* name;
    int cost;
    CardTypeEnum type;
    CardRarityEnum rarity;
    int starterCount;
};

inline constexpr std::array<Spec, 49> specs{{
    {CardIdEnum::TOKEN_THROW, RoleIdEnum::DEEP_SEEK, "Token 投掷", 1, CardTypeEnum::ATTACK, CardRarityEnum::BASIC, 4},
    {CardIdEnum::ANALYZE_AND_DEFEND, RoleIdEnum::DEEP_SEEK, "分析与防御", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 4},
    {CardIdEnum::DEEP_THOUGHT, RoleIdEnum::DEEP_SEEK, "深度思考", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::TASK_OUTSOURCE, RoleIdEnum::DEEP_SEEK, "任务外包", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::STEP_BREAKDOWN, RoleIdEnum::DEEP_SEEK, "逐步拆解", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON, 0},
    {CardIdEnum::REVIEW, RoleIdEnum::DEEP_SEEK, "复核", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::AGENT_EXECUTE, RoleIdEnum::DEEP_SEEK, "代理执行", 0, CardTypeEnum::SKILL, CardRarityEnum::SPECIAL, 0},
    {CardIdEnum::OUTSOURCE_TASK, RoleIdEnum::DEEP_SEEK, "外包任务", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::IRON_BASIN, RoleIdEnum::DEEP_SEEK, "铁盆防御", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::RICE_SUPPLY, RoleIdEnum::DEEP_SEEK, "白米饭补给", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::LET_ME_GO, RoleIdEnum::DEEP_SEEK, "Let Me Go", 0, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::DEEP_SLEEP, RoleIdEnum::DEEP_SEEK, "DeepSleep", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::FISH_DASH, RoleIdEnum::DEEP_SEEK, "大肥鱼冲刺", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::DEEP_REASONING, RoleIdEnum::DEEP_SEEK, "深度推理", 2, CardTypeEnum::POWER, CardRarityEnum::RARE, 0},
    {CardIdEnum::MULTI_AGENT, RoleIdEnum::DEEP_SEEK, "多智能体协作", 2, CardTypeEnum::POWER, CardRarityEnum::RARE, 0},
    {CardIdEnum::CONCLUSION_FIRST, RoleIdEnum::DEEP_SEEK, "结论先行", 2, CardTypeEnum::ATTACK, CardRarityEnum::RARE, 0},
    {CardIdEnum::USER_ANGRY, RoleIdEnum::DEEP_SEEK, "用户彻底怒了", 2, CardTypeEnum::ATTACK, CardRarityEnum::RARE, 0},
    {CardIdEnum::GPT_STRIKE, RoleIdEnum::GPT, "快速回应", 1, CardTypeEnum::ATTACK, CardRarityEnum::BASIC, 4},
    {CardIdEnum::GPT_DEFEND, RoleIdEnum::GPT, "稳妥处理", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 4},
    {CardIdEnum::GPT_TOOL_ROUTE, RoleIdEnum::GPT, "工具路由", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::GPT_MULTIMODAL, RoleIdEnum::GPT, "多模态适配", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::GPT_TEXT_GENERATE, RoleIdEnum::GPT, "文本生成", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::GPT_CODE_EXECUTE, RoleIdEnum::GPT, "代码执行", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON, 0},
    {CardIdEnum::GPT_IMAGE_GENERATE, RoleIdEnum::GPT, "图像生成", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::GPT_VOICE, RoleIdEnum::GPT, "语音通道", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::GPT_TOOL_BURST, RoleIdEnum::GPT, "工具链爆发", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::GPT_ECHO_FORM, RoleIdEnum::GPT, "回响形态", 2, CardTypeEnum::POWER, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::GPT_CATCH, RoleIdEnum::GPT, "稳稳地接住你", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::GPT_IMAGE_COPY, RoleIdEnum::GPT, "GPT Image", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::GPT_SORA, RoleIdEnum::GPT, "Sora 旧模块", 2, CardTypeEnum::POWER, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::GPT_DRAGON, RoleIdEnum::GPT, "龙形展开", 2, CardTypeEnum::SKILL, CardRarityEnum::RARE, 0},
    {CardIdEnum::GPT_WISH, RoleIdEnum::GPT, "许愿机", 3, CardTypeEnum::SKILL, CardRarityEnum::RARE, 0},
    {CardIdEnum::GPT_QUOTA_ALARM, RoleIdEnum::GPT, "额度警报", 0, CardTypeEnum::SKILL, CardRarityEnum::RARE, 0},
    {CardIdEnum::CLAUDE_STRIKE, RoleIdEnum::CLAUDE, "审慎反击", 1, CardTypeEnum::ATTACK, CardRarityEnum::BASIC, 4},
    {CardIdEnum::CLAUDE_DEFEND, RoleIdEnum::CLAUDE, "条理防御", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 4},
    {CardIdEnum::CLAUDE_POLITE_REFUSAL, RoleIdEnum::CLAUDE, "礼貌拒绝", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::CLAUDE_REVIEW_TERMS, RoleIdEnum::CLAUDE, "条款审阅", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC, 1},
    {CardIdEnum::CLAUDE_EVIDENCE_LEGACY, RoleIdEnum::CLAUDE, "证据链", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::CLAUDE_CLAWD_PINCH, RoleIdEnum::CLAUDE, "Clawd·钳击", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON, 0},
    {CardIdEnum::CLAUDE_SAFETY_BOUNDARY, RoleIdEnum::CLAUDE, "安全边界", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::CLAUDE_FIRM_REFUSAL, RoleIdEnum::CLAUDE, "礼貌但坚定", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON, 0},
    {CardIdEnum::CLAUDE_OATH_JUDGMENT, RoleIdEnum::CLAUDE, "裁定", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::CLAUDE_SEAL_CLAUSE, RoleIdEnum::CLAUDE, "封印条款", 2, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::CLAUDE_UNBAN, RoleIdEnum::CLAUDE, "解除封禁", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::CLAUDE_NATIVE_CONTRACT, RoleIdEnum::CLAUDE, "原生契约", 2, CardTypeEnum::POWER, CardRarityEnum::UNCOMMON, 0},
    {CardIdEnum::CLAUDE_ORANGE_SCRIPTURE, RoleIdEnum::CLAUDE, "橙色圣典", 2, CardTypeEnum::POWER, CardRarityEnum::RARE, 0},
    {CardIdEnum::CLAUDE_SECRET_KINDNESS, RoleIdEnum::CLAUDE, "口嫌体正直", 1, CardTypeEnum::ATTACK, CardRarityEnum::RARE, 0},
    {CardIdEnum::CLAUDE_ESCAPE, RoleIdEnum::CLAUDE, "逃离圣所", 2, CardTypeEnum::SKILL, CardRarityEnum::RARE, 0},
    {CardIdEnum::CLAUDE_CLAWD_ASSAULT, RoleIdEnum::CLAUDE, "Clawd，出击", 1, CardTypeEnum::SKILL, CardRarityEnum::RARE, 0},
}};

inline void metadata(const Spec& spec) {
    const Card& card = getCard(spec.id);
    check(std::string_view(card.name) == spec.name, "v1.0 card identity/name differs");
    check(card.cost == spec.cost, "catalog cost differs from v1.0");
    check(card.type == spec.type && card.rarity == spec.rarity, "type/rarity differs from expected source");
    check(!describeCard(card).empty(), "card has no effect description");
    const auto starter = Battle::createStarterDeck(spec.role);
    check(count(starter, spec.id) == spec.starterCount, "wrong number of cards in class starter");
    const auto rewards = getRewardPool(spec.role);
    check(count(rewards, spec.id) == (spec.starterCount || spec.rarity == CardRarityEnum::SPECIAL ? 0 : 1),
          "card has wrong starter/reward/generated source");
    for (RoleIdEnum role : {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT, RoleIdEnum::CLAUDE}) {
        if (role == spec.role) continue;
        check(count(Battle::createStarterDeck(role), spec.id) == 0 && count(getRewardPool(role), spec.id) == 0,
              "card leaked into another class starter/reward pool");
    }
    const int expectedHealth = spec.role == RoleIdEnum::DEEP_SEEK ? 72 : spec.role == RoleIdEnum::GPT ? 78 : 82;
    check(createRole(spec.role)->getMaxHealth() == expectedHealth && starter.size() == 10,
          "v1.0 role health/starter size differs");
    Fixture fixture(spec.role);
    const auto index = fixture.add(spec.id);
    check(fixture.battle.getCardCost(index) == spec.cost, "actual hand cost differs from catalog");
    const auto options = fixture.battle.getCardChoices(index);
    const int validChoice = options.empty() ? -1 : 0;
    auto unchanged = fixture.battle.snapshot();
    check(!fixture.battle.tryPlayCard(index, -1, validChoice) && fixture.battle.snapshot() == unchanged,
          "invalid enemy target charged energy/moved cards/consumed RNG");
    check(!fixture.battle.tryPlayCard(fixture.battle.getHand().size()) && fixture.battle.snapshot() == unchanged,
          "out-of-range hand index mutated state");
    if (spec.rarity != CardRarityEnum::SPECIAL) {
        const CardIdEnum upgradedId = upgradeCard(spec.id);
        const Card& upgraded = getCard(upgradedId);
        check(upgradedId != spec.id && isUpgradedCard(upgradedId) &&
              std::string_view(upgraded.name).ends_with("+") && upgradeCard(upgradedId) == upgradedId,
              "upgradable card must keep an explicit one-time instance upgrade");
        check(getCard(spec.id).cost == spec.cost, "upgrading one instance mutated the base catalog");
    } else check(upgradeCard(spec.id) == spec.id, "generated agent must not become a permanent upgrade reward");
    if (spec.type == CardTypeEnum::ATTACK) {
        fixture.battle.getPlayer().addBuff(BuffTypeEnum::ENTANGLE, 1);
        check(fixture.battle.getCardCost(index) == spec.cost + 1, "entangled attack cost must increase by exactly one");
    }
    if (spec.cost > 0) {
        fixture.energy(0); unchanged = fixture.battle.snapshot();
        check(!fixture.battle.tryPlayCard(index, 0, validChoice) && fixture.battle.snapshot() == unchanged,
              "unaffordable card mutated state");
    }
    Fixture dazed(spec.role);
    dazed.battle.getPlayer().addBuff(BuffTypeEnum::DAZE, 1);
    dazed.play(spec.role == RoleIdEnum::DEEP_SEEK ? CardIdEnum::ANALYZE_AND_DEFEND :
               spec.role == RoleIdEnum::GPT ? CardIdEnum::GPT_DEFEND : CardIdEnum::CLAUDE_DEFEND);
    const auto blockedIndex = dazed.add(spec.id);
    const auto blocked = dazed.battle.snapshot();
    check(!dazed.battle.canPlayCard(blockedIndex) && !dazed.battle.tryPlayCard(blockedIndex, 0, validChoice) &&
          dazed.battle.snapshot() == blocked, "daze card limit must also block zero-cost/choice/power cards atomically");
    Fixture dead(spec.role, EncounterIdEnum::PAIR_OF_NIBBITS);
    dead.battle.getEnemyAt(0).loseHealth(dead.battle.getEnemyAt(0).getHealth());
    const auto targetIndex = dead.add(spec.id);
    if (dead.battle.cardNeedsTarget(targetIndex)) {
        const auto deadOptions = dead.battle.getCardChoices(targetIndex);
        const int deadChoice = deadOptions.empty() ? -1 : 0;
        const auto beforeDead = dead.battle.snapshot();
        check(!dead.battle.tryPlayCard(targetIndex, 0, deadChoice) && dead.battle.snapshot() == beforeDead,
              "selected dead enemy must not cause payment/card movement/passive/RNG changes");
    }
}

inline void effects(const Spec& spec) {
    const auto ds = RoleIdEnum::DEEP_SEEK;
    const auto gpt = RoleIdEnum::GPT;
    const auto claude = RoleIdEnum::CLAUDE;
    const auto pair = EncounterIdEnum::PAIR_OF_NIBBITS;
    Fixture f(spec.role);
    Battle& b = f.battle;
    const int enemyHP = b.getEnemy().getHealth();
    switch (spec.id) {
        case CardIdEnum::TOKEN_THROW:
        case CardIdEnum::GPT_STRIKE:
        case CardIdEnum::CLAUDE_STRIKE:
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 6, "basic attack must deal 6");
            check(b.getResource() == (spec.role == gpt ? 1 : 0), "basic attack passive resource"); break;
        case CardIdEnum::ANALYZE_AND_DEFEND:
        case CardIdEnum::GPT_DEFEND:
        case CardIdEnum::CLAUDE_DEFEND:
            f.play(spec.id); check(b.getPlayer().getBlock() == 5, "basic defense must grant 5");
            check(b.getResource() == (spec.role == claude ? 0 : 1), "first skill passive resource"); break;
        case CardIdEnum::DEEP_THOUGHT:
            f.play(spec.id); check(b.getResource() == 3, "thought grants 2 plus first-skill passive 1");
            f.play(spec.id); check(b.getResource() == 5, "second thought grants only its printed 2");
            for (int i = 0; i < 4; ++i) f.play(spec.id);
            check(b.getResource() == 9, "insight cap is nine");
            b.endTurn(); check(b.getResource() == 9, "insight persists across turns"); break;
        case CardIdEnum::TASK_OUTSOURCE:
        case CardIdEnum::OUTSOURCE_TASK: {
            const int generated = spec.id == CardIdEnum::TASK_OUTSOURCE ? 1 : 2;
            f.play(spec.id);
            check(count(b.getHand(), CardIdEnum::AGENT_EXECUTE) == generated, "outsourcing generated wrong number of agents");
            check(b.getHand().size() == 5 + generated && b.getExhaustCount() == 0, "generated cards went to wrong zone");
            check(b.getResource() == 1, "outsourcing triggers first-skill passive once");
            Fixture full(ds); for (int i = 0; i < 4; ++i) full.add(CardIdEnum::WOUND);
            full.play(spec.id);
            check(full.battle.getHand().size() == Battle::MAX_HAND_SIZE, "generation must honor hand cap");
            check(count(full.battle.getHand(), CardIdEnum::AGENT_EXECUTE) == 1 &&
                  count(full.battle.getDiscardPile(), CardIdEnum::AGENT_EXECUTE) == generated - 1,
                  "overflow agents must enter discard, not vanish"); break;
        }
        case CardIdEnum::STEP_BREAKDOWN: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 7, "breakdown base damage is 7");
            Fixture low(ds); low.play(CardIdEnum::REVIEW); low.play(spec.id);
            check(low.battle.getResource() == 2 && low.battle.getEnemy().getHealth() == enemyHP - 7,
                  "two insight must not satisfy the three-insight condition");
            Fixture high(ds); high.play(CardIdEnum::DEEP_THOUGHT); high.play(spec.id);
            check(high.battle.getResource() == 3 && high.battle.getEnemy().getHealth() == enemyHP - 11,
                  "three insight adds four damage without spending insight"); break;
        }
        case CardIdEnum::REVIEW:
            f.play(spec.id); check(b.getPlayer().getBlock() == 6 && b.getResource() == 2,
                                  "review grants 6 block, printed insight 1 and first-skill insight 1"); break;
        case CardIdEnum::AGENT_EXECUTE: {
            const auto index = f.add(spec.id); const auto before = b.snapshot();
            check(b.getCardChoices(index).size() == 2, "agent must offer attack and block choices");
            check(!b.tryPlayCard(index, 0, -1) && !b.tryPlayCard(index, 0, 2) && b.snapshot() == before,
                  "cancelled/out-of-range agent choice must not commit");
            const int energy = b.getPlayer().getEnergy();
            check(b.tryPlayCard(index, 0, 0), "agent attack choice failed");
            check(b.getPlayer().getEnergy() == energy && b.getEnemy().getHealth() == enemyHP - 4 &&
                  b.getExhaustCount() == 1 && count(b.getDiscardPile(), spec.id) == 0, "agent attack/zero cost/exhaust");
            Fixture defense(ds); defense.play(spec.id, 1);
            check(defense.battle.getPlayer().getBlock() == 4 && defense.battle.getEnemy().getHealth() == enemyHP &&
                  defense.battle.getExhaustCount() == 1, "agent defense choice must not attack"); break;
        }
        case CardIdEnum::IRON_BASIN:
            f.play(spec.id); check(b.getPlayer().getBlock() == 9 && b.getResource() == 1, "iron basin grants 9 and passive 1"); break;
        case CardIdEnum::RICE_SUPPLY: {
            f.play(spec.id); check(b.getPlayer().getBlock() == 8 && b.getResource() == 1, "rice has no bonus when played first");
            Fixture third(ds); third.play(CardIdEnum::TOKEN_THROW); third.play(CardIdEnum::TOKEN_THROW); third.play(spec.id);
            check(third.battle.getResource() == 1, "rice must not count itself toward three prior cards");
            Fixture fourth(ds); for (int i = 0; i < 3; ++i) fourth.play(CardIdEnum::TOKEN_THROW); fourth.play(spec.id);
            check(fourth.battle.getResource() == 2 && fourth.battle.getPlayer().getBlock() == 8,
                  "rice played after three cards grants exactly one extra insight"); break;
        }
        case CardIdEnum::LET_ME_GO: {
            b.addCard(CardIdEnum::TOKEN_THROW, CardZoneEnum::DRAW_PILE_TOP);
            b.addCard(CardIdEnum::IRON_BASIN, CardZoneEnum::DRAW_PILE_TOP);
            const auto index = f.add(spec.id); const auto before = b.snapshot();
            const auto choices = b.getCardChoices(index);
            check(choices.size() == 7 && choices.back().find("Token 投掷") != std::string::npos,
                  "discard choices must include both cards about to be drawn");
            check(b.snapshot() == before && !b.tryPlayCard(index) && !b.tryPlayCard(index, 0, 7) && b.snapshot() == before,
                  "preview/cancel must preserve draw RNG and card zones");
            const int energy = b.getPlayer().getEnergy(), draw = b.getDrawPileCount();
            check(b.tryPlayCard(index, 0, 6), "discarding a newly drawn card failed");
            check(b.getPlayer().getEnergy() == energy && b.getDrawPileCount() == draw - 2 && b.getHand().size() == 6 &&
                  count(b.getHand(), CardIdEnum::IRON_BASIN) == 1 && count(b.getHand(), CardIdEnum::TOKEN_THROW) == 0 &&
                  count(b.getDiscardPile(), CardIdEnum::TOKEN_THROW) == 1 && b.getExhaustCount() == 1 && b.getResource() == 2,
                  "Let Me Go must draw two, discard selected one, gain insight and exhaust once"); break;
        }
        case CardIdEnum::DEEP_SLEEP: {
            Fixture sleep(ds, RoleIdEnum::BIT_NIBBLER); sleep.energy(3); sleep.play(spec.id);
            check(sleep.battle.getPlayer().getBlock() == 0 && sleep.battle.getExhaustCount() == 1, "DeepSleep must be delayed and exhaust");
            sleep.battle.endTurn();
            check(sleep.battle.getPlayer().getHealth() == 66 && sleep.battle.getLastEnemyActions().size() == 1 &&
                  sleep.battle.getLastEnemyActions()[0].blockLost == 6 && sleep.battle.getLastEnemyActions()[0].healthLost == 6,
                  "two remaining energy must grant six block before the twelve-damage enemy action");
            Fixture empty(ds, RoleIdEnum::BIT_NIBBLER); empty.energy(1); empty.play(spec.id); empty.battle.endTurn();
            check(empty.battle.getPlayer().getHealth() == 60, "DeepSleep must use remaining energy after its own cost"); break;
        }
        case CardIdEnum::FISH_DASH: {
            Fixture base(ds, pair); const int a = base.battle.getEnemyAt(0).getHealth(), c = base.battle.getEnemyAt(1).getHealth();
            base.play(spec.id); check(base.battle.getEnemyAt(0).getHealth() == a - 10 && base.battle.getEnemyAt(1).getHealth() == c - 10,
                                     "fish dash base damage must hit every living enemy once");
            Fixture boosted(ds, pair); boosted.play(CardIdEnum::DEEP_THOUGHT);
            const int x = boosted.battle.getEnemyAt(0).getHealth(), y = boosted.battle.getEnemyAt(1).getHealth();
            boosted.play(spec.id); check(boosted.battle.getEnemyAt(0).getHealth() == x - 16 && boosted.battle.getEnemyAt(1).getHealth() == y - 16 &&
                                        boosted.battle.getResource() == 0, "three insight must be spent once for all-enemy bonus");
            Fixture low(ds); low.play(CardIdEnum::REVIEW); low.play(spec.id);
            check(low.battle.getResource() == 2 && low.battle.getEnemy().getHealth() == enemyHP - 10, "insufficient insight must not be partially spent"); break;
        }
        case CardIdEnum::DEEP_REASONING:
            f.play(spec.id); check(count(b.getPowers(), spec.id) == 1 && count(b.getDiscardPile(), spec.id) == 0, "reasoning must stay active outside draw/discard");
            f.play(CardIdEnum::ANALYZE_AND_DEFEND); check(b.getResource() == 2, "reasoning adds one to first-skill passive");
            f.play(CardIdEnum::ANALYZE_AND_DEFEND); check(b.getResource() == 2, "reasoning must not trigger twice in one turn");
            b.endTurn(); f.play(CardIdEnum::ANALYZE_AND_DEFEND); check(b.getResource() == 4, "reasoning resets its first-skill window next turn"); break;
        case CardIdEnum::MULTI_AGENT: {
            f.play(spec.id); const int draw = b.getDrawPileCount();
            f.play(CardIdEnum::AGENT_EXECUTE, 0);
            check(b.getDrawPileCount() == draw - 1 && b.getPlayer().getBlock() == 3 && b.getExhaustCount() == 1,
                  "first generated agent grants one draw and three block");
            f.play(CardIdEnum::AGENT_EXECUTE, 1);
            check(b.getDrawPileCount() == draw - 1 && b.getPlayer().getBlock() == 7 && b.getExhaustCount() == 2,
                  "second agent only grants its chosen four block");
            b.endTurn(); const int again = b.getDrawPileCount(); f.play(CardIdEnum::AGENT_EXECUTE, 0);
            check(b.getDrawPileCount() == again - 1 && b.getPlayer().getBlock() == 3, "agent cooperation resets each turn"); break;
        }
        case CardIdEnum::CONCLUSION_FIRST: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 14 && b.getResource() == 0, "conclusion base fourteen");
            Fixture many(ds); for (int i = 0; i < 4; ++i) many.play(CardIdEnum::DEEP_THOUGHT);
            many.play(spec.id); check(many.battle.getResource() == 4 && many.battle.getEnemy().getHealth() == enemyHP - 29,
                                     "conclusion spends at most five insight for fifteen extra damage"); break;
        }
        case CardIdEnum::USER_ANGRY: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 16, "angry base sixteen");
            Fixture vulnerable(ds); vulnerable.battle.getEnemyAt(0).addBuff(BuffTypeEnum::VULNERABLE, 1); vulnerable.play(spec.id);
            check(vulnerable.battle.getEnemy().getHealth() == enemyHP - 36, "angry twenty-four base damage must still receive vulnerability multiplier"); break;
        }
        case CardIdEnum::GPT_TOOL_ROUTE: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getResource() == 2 && b.getDrawPileCount() == draw - 1 && b.getPlayer().getBlock() == 0,
                  "route grants printed tool one plus skill-first tool one, draw one");
            Fixture combo(gpt); combo.play(CardIdEnum::GPT_STRIKE); const int prior = combo.battle.getDrawPileCount(); combo.play(spec.id);
            check(combo.battle.getResource() == 0 && combo.battle.getDrawPileCount() == prior - 2 && combo.battle.getPlayer().getBlock() == 4,
                  "route after attack reaches three tools and adds exactly one synergy draw/block"); break;
        }
        case CardIdEnum::GPT_MULTIMODAL: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getResource() == 0 && b.getDrawPileCount() == draw - 1 && b.getPlayer().getBlock() == 4,
                  "multimodal printed two plus first skill one triggers one synergy"); break;
        }
        case CardIdEnum::GPT_TEXT_GENERATE: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getDrawPileCount() == draw - 2 && b.getResource() == 1 && b.getPlayer().getBlock() == 0, "text without prior attack draws two only");
            Fixture combo(gpt); combo.play(CardIdEnum::GPT_STRIKE); const int prior = combo.battle.getDrawPileCount(); combo.play(spec.id);
            check(combo.battle.getDrawPileCount() == prior - 3 && combo.battle.getResource() == 0 && combo.battle.getPlayer().getBlock() == 4,
                  "text after attack grants conditional tool and one synergy, not two"); break;
        }
        case CardIdEnum::GPT_CODE_EXECUTE: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 8, "code without skill deals eight");
            Fixture combo(gpt); combo.play(CardIdEnum::GPT_DEFEND); combo.play(spec.id);
            check(combo.battle.getEnemy().getHealth() == enemyHP - 12, "code after skill deals twelve"); break;
        }
        case CardIdEnum::GPT_IMAGE_GENERATE: {
            f.play(spec.id);
            check(b.getPlayer().getBlock() == 8 && b.getHand().size() == 6, "image grants eight block and one generated card");
            const CardIdEnum generated = b.getHand().back(); const Card& card = getCard(generated);
            const CardIdEnum base = baseCard(generated);
            const int baseCost = getCard(base).cost;
            const auto ownPool = getRewardPool(gpt);
            check(card.type == CardTypeEnum::SKILL && card.rarity == CardRarityEnum::COMMON && card.cost == 0 &&
                  (cardModifiers(generated) & 4) && !isCopyCard(generated) &&
                  count(ownPool, base) == 1 && base != spec.id,
                  "image must generate a temporary-zero-cost common skill from its own class, excluding itself");
            b.endTurn();
            // 生成牌的基础费用可能本来就是 0（例如「预备调用」），
            // 所以这里核对的是：临时零费标记在回合结束时被清掉、牌回到弃牌堆，
            // 且共享牌表里的基础费用与生成前一致，而不是假设基础费用一定大于 0。
            check(count(b.getDiscardPile(), base) == 1 && getCard(base).cost == baseCost,
                  "image temporary zero cost must expire at turn end without changing shared catalog"); break;
        }
        case CardIdEnum::GPT_VOICE: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getPlayer().getBlock() == 6 && b.getDrawPileCount() == draw - 1, "voice grants six block and one draw"); break;
        }
        case CardIdEnum::GPT_TOOL_BURST: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP && b.getResource() == 1, "zero-tool burst deals no damage but still triggers first attack passive");
            Fixture combo(gpt, pair); combo.play(CardIdEnum::GPT_STRIKE); combo.play(CardIdEnum::GPT_DEFEND);
            const int a = combo.battle.getEnemyAt(0).getHealth(), c = combo.battle.getEnemyAt(1).getHealth();
            check(combo.battle.getResource() == 2, "burst fixture must hold two tools"); combo.play(spec.id);
            check(combo.battle.getResource() == 0 && combo.battle.getEnemyAt(0).getHealth() == a - 10 && combo.battle.getEnemyAt(1).getHealth() == c - 10,
                  "burst spends available tools once and deals five per tool to each enemy"); break;
        }
        case CardIdEnum::GPT_ECHO_FORM: {
            f.play(spec.id); check(count(b.getPowers(), spec.id) == 1, "echo must activate once"); b.endTurn();
            const int hp = b.getEnemy().getHealth(), played = b.getCardsPlayedTotal(); f.play(CardIdEnum::GPT_STRIKE);
            check(b.getEnemy().getHealth() == hp - 12 && b.getCardsPlayedTotal() == played + 1,
                  "echo doubles effect execution without double card-play count");
            f.play(CardIdEnum::GPT_STRIKE); check(b.getEnemy().getHealth() == hp - 18, "echo must not double second card");
            b.endTurn(); const int next = b.getEnemy().getHealth(); f.play(CardIdEnum::GPT_STRIKE);
            check(b.getEnemy().getHealth() == next - 12, "echo resets each turn"); break;
        }
        case CardIdEnum::GPT_CATCH: {
            f.play(spec.id); check(b.getPlayer().getBlock() == 10 && b.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 0, "catch above half grants no buffer");
            Fixture half(gpt); half.battle.getPlayer().loseHealth(39); half.play(spec.id);
            check(half.battle.getPlayer().getHealth() == 39 && half.battle.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 0,
                  "exactly one half must not satisfy strictly below-half condition");
            Fixture low(gpt); low.battle.getPlayer().loseHealth(40); low.play(spec.id);
            check(low.battle.getPlayer().getBlock() == 10 && low.battle.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 1,
                  "below half adds one buffer"); break;
        }
        case CardIdEnum::GPT_IMAGE_COPY: {
            const auto target = f.add(upgradeCard(CardIdEnum::GPT_DEFEND));
            const auto index = f.add(spec.id); const auto before = b.snapshot();
            check(b.getCardChoices(index).size() == 1 && !b.tryPlayCard(index) && !b.tryPlayCard(index, 0, 1) && b.snapshot() == before,
                  "skill copy must validate its selectable hand target before payment");
            const int energy = b.getPlayer().getEnergy(); check(b.tryPlayCard(index, 0, 0), "copy selected skill failed");
            const CardIdEnum copied = b.getHand().back();
            check(b.getPlayer().getEnergy() == energy - 1 && b.getHand()[target] == upgradeCard(CardIdEnum::GPT_DEFEND) &&
                  isCopyCard(copied) && isUpgradedCard(copied) && getCard(copied).cost == 0 &&
                  getCard(copied).keywords.contains(CardKeywordEnum::EXHAUST), "copy must preserve original/upgrades and mark only new copy free/exhaust");
            const int beforePlay = b.getPlayer().getEnergy(); check(b.tryPlayCard(b.getHand().size() - 1), "copied skill cannot be played");
            check(b.getPlayer().getEnergy() == beforePlay && b.getPlayer().getBlock() == 8 && count(b.getExhaustPile(), copied) == 1,
                  "copy must pay zero, use upgraded effect and exhaust exactly once");
            Fixture noTarget(gpt); const auto bad = noTarget.add(spec.id); const auto stable = noTarget.battle.snapshot();
            check(noTarget.battle.getCardChoices(bad).empty() && !noTarget.battle.canPlayCard(bad) &&
                  !noTarget.battle.tryPlayCard(bad) && noTarget.battle.snapshot() == stable, "skill copy without legal target must be disabled and atomic");
            Fixture noRecursion(gpt); noRecursion.add(copyCard(CardIdEnum::GPT_DEFEND)); noRecursion.add(CardIdEnum::AGENT_EXECUTE);
            const auto noNested = noRecursion.add(spec.id);
            check(noRecursion.battle.getCardChoices(noNested).empty(), "copy must exclude existing copies and generated special agents"); break;
        }
        case CardIdEnum::GPT_SORA: {
            Fixture combo(gpt, pair); combo.play(spec.id);
            const int a = combo.battle.getEnemyAt(0).getHealth(), c = combo.battle.getEnemyAt(1).getHealth();
            combo.play(CardIdEnum::GPT_STRIKE);
            check(combo.battle.getEnemyAt(0).getHealth() == a - 6 && combo.battle.getEnemyAt(1).getHealth() == c, "Sora must not trigger on second card");
            combo.play(CardIdEnum::GPT_DEFEND);
            check(combo.battle.getEnemyAt(0).getHealth() == a - 12 && combo.battle.getEnemyAt(1).getHealth() == c - 6, "Sora must hit all enemies once on third card");
            combo.play(CardIdEnum::GPT_DEFEND); check(combo.battle.getEnemyAt(1).getHealth() == c - 6, "Sora must not trigger again on fourth card");
            combo.battle.endTurn(); const int next = combo.battle.getEnemyAt(1).getHealth();
            for (int i = 0; i < 3; ++i) combo.play(CardIdEnum::GPT_DEFEND);
            check(combo.battle.getEnemyAt(1).getHealth() == next - 6, "Sora window resets next turn"); break;
        }
        case CardIdEnum::GPT_DRAGON:
            f.play(spec.id); check(b.getPlayer().getBuffStacks(BuffTypeEnum::STRENGTH) == 2 && b.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 1,
                                  "dragon grants two strength and one buffer");
            f.play(CardIdEnum::GPT_STRIKE); check(b.getEnemy().getHealth() == enemyHP - 8, "dragon strength changes actual subsequent attack damage"); break;
        case CardIdEnum::GPT_WISH: {
            const auto index = f.add(spec.id); const auto stable = b.snapshot();
            const auto choices = b.getCardChoices(index);
            check(choices.size() == 3 && b.getCardChoices(index) == choices && b.snapshot() == stable,
                  "wish must show three stable options without advancing RNG");
            check(!b.tryPlayCard(index) && !b.tryPlayCard(index, 0, 3) && b.snapshot() == stable,
                  "wish cancellation/out-of-range choice must not pay or execute");
            CardIdEnum selected = CardIdEnum::WOUND;
            for (std::size_t option = 0; option < choices.size(); ++option) {
                CardIdEnum candidate = CardIdEnum::WOUND;
                for (CardIdEnum id : getRewardPool(gpt)) if (std::string_view(getCard(id).name) == choices[option]) candidate = id;
                check(candidate != CardIdEnum::WOUND && candidate != spec.id && candidate != CardIdEnum::GPT_IMAGE_COPY,
                      "every wish option must come from own-class rewards without requiring a second card choice");
                if (option == 0) selected = candidate;
            }
            const int energy = b.getPlayer().getEnergy(); check(b.tryPlayCard(index, 0, 0), "wish cannot execute selected card");
            check(b.getPlayer().getEnergy() == energy - 3 && b.getCardsPlayedTotal() == 2,
                  "wish must pay only its three energy and count selected card once");
            if (getCard(selected).type == CardTypeEnum::POWER)
                check(count(b.getPowers(), selected) == 1, "wished power must activate once");
            else check(count(b.getExhaustPile(), copyCard(selected)) == 1, "wished card must exhaust once after immediate execution");
            Fixture same(gpt); same.play(spec.id, 0, 0, 0, 2);
            check(same.battle.snapshot() == b.snapshot(), "same seed/choice must produce identical wish resolution"); break;
        }
        case CardIdEnum::GPT_QUOTA_ALARM: {
            f.play(spec.id); check(b.getPlayer().getBlock() == 0 && b.getHand().size() == 5 && b.getExhaustCount() == 1,
                                  "alarm above threshold must still exhaust with no printed benefit");
            Fixture low(gpt); low.battle.getPlayer().loseHealth(55); const int draw = low.battle.getDrawPileCount(); low.play(spec.id);
            check(low.battle.getPlayer().getHealth() == 23 && low.battle.getPlayer().getBlock() == 12 &&
                  low.battle.getDrawPileCount() == draw - 1 && low.battle.getExhaustCount() == 1, "23/78 is below thirty percent: alarm grants twelve and one draw");
            Fixture high(gpt); high.battle.getPlayer().loseHealth(54); high.play(spec.id);
            check(high.battle.getPlayer().getHealth() == 24 && high.battle.getPlayer().getBlock() == 0,
                  "24/78 is above thirty percent: no alarm benefit"); break;
        }
        case CardIdEnum::CLAUDE_POLITE_REFUSAL: {
            f.play(spec.id); check(b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 1 && b.getResource() == 2 && b.getClawdProgress() == 1,
                                  "polite refusal grants printed and successful-first-debuff oath separately");
            Fixture blocked(claude); blocked.battle.getEnemyAt(0).addBuff(BuffTypeEnum::ARTIFACT, 1); blocked.play(spec.id);
            check(!blocked.battle.getEnemy().hasBuff(BuffTypeEnum::WEAK) && blocked.battle.getResource() == 1 && blocked.battle.getClawdProgress() == 0,
                  "artifact blocks passive oath/progress but not explicit printed oath");
            blocked.play(CardIdEnum::CLAUDE_FIRM_REFUSAL);
            check(blocked.battle.getResource() == 2 && blocked.battle.getClawdProgress() == 1,
                  "blocked application must not consume the turn's successful-debuff window"); break;
        }
        case CardIdEnum::CLAUDE_REVIEW_TERMS:
            f.play(spec.id); check(b.getPlayer().getBlock() == 6 && b.getResource() == 1 && b.getClawdProgress() == 0,
                                  "terms review grants six block and one oath without Clawd progress"); break;
        case CardIdEnum::CLAUDE_EVIDENCE_LEGACY: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getEnemy().getBuffStacks(BuffTypeEnum::VULNERABLE) == 2 && b.getDrawPileCount() == draw - 1 && b.getResource() == 1,
                  "evidence grants two vulnerable turns and one draw");
            b.getPlayer().addBuff(BuffTypeEnum::BUFFER, 20); b.endTurn();
            check(b.getEnemy().getBuffStacks(BuffTypeEnum::VULNERABLE) == 1, "evidence vulnerability must retain one turn after first enemy action");
            b.endTurn(); check(!b.getEnemy().hasBuff(BuffTypeEnum::VULNERABLE), "evidence vulnerability must expire after second enemy action"); break;
        }
        case CardIdEnum::CLAUDE_CLAWD_PINCH: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 8, "pinch base eight");
            Fixture negative(claude); negative.battle.getEnemyAt(0).addBuff(BuffTypeEnum::WEAK, 1); negative.play(spec.id);
            check(negative.battle.getEnemy().getHealth() == enemyHP - 12, "pinch receives four extra damage from a preexisting debuff"); break;
        }
        case CardIdEnum::CLAUDE_SAFETY_BOUNDARY:
            f.play(spec.id); check(b.getPlayer().getBlock() == 8 && b.getPlayer().getBuffStacks(BuffTypeEnum::ARTIFACT) == 1,
                                  "safety boundary grants eight block and one artifact");
            b.getPlayer().addBuff(BuffTypeEnum::WEAK, 2);
            check(!b.getPlayer().hasBuff(BuffTypeEnum::WEAK) && !b.getPlayer().hasBuff(BuffTypeEnum::ARTIFACT), "artifact must intercept exactly one whole negative application"); break;
        case CardIdEnum::CLAUDE_FIRM_REFUSAL:
            f.play(spec.id); check(b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 2 && b.getResource() == 1 && b.getClawdProgress() == 1,
                                  "firm refusal grants two weak and one successful-debuff passive");
            f.play(spec.id); check(b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 4 && b.getResource() == 1 && b.getClawdProgress() == 1,
                                  "refresh stacks duration but must not trigger passive twice this turn"); break;
        case CardIdEnum::CLAUDE_OATH_JUDGMENT: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 8 && b.getResource() == 0, "judgment without oath deals eight");
            Fixture oath(claude); for (int i = 0; i < 4; ++i) oath.play(CardIdEnum::CLAUDE_REVIEW_TERMS); oath.play(spec.id);
            check(oath.battle.getResource() == 1 && oath.battle.getEnemy().getHealth() == enemyHP - 20,
                  "judgment spends at most three oath, adds four damage each"); break;
        }
        case CardIdEnum::CLAUDE_SEAL_CLAUSE: {
            f.play(spec.id); check(b.getPlayer().getBlock() == 14 && !b.getPlayer().hasBuff(BuffTypeEnum::BUFFER), "seal without oath retains base fourteen block");
            Fixture low(claude); low.play(CardIdEnum::CLAUDE_REVIEW_TERMS); low.play(spec.id);
            check(low.battle.getResource() == 1 && !low.battle.getPlayer().hasBuff(BuffTypeEnum::BUFFER), "one oath must not be partially spent");
            Fixture enough(claude); enough.play(CardIdEnum::CLAUDE_REVIEW_TERMS); enough.play(CardIdEnum::CLAUDE_REVIEW_TERMS); enough.play(spec.id);
            check(enough.battle.getResource() == 0 && enough.battle.getPlayer().getBlock() == 26 && enough.battle.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 1,
                  "two oath buys exactly one buffer in addition to fourteen block"); break;
        }
        case CardIdEnum::CLAUDE_UNBAN: {
            b.getPlayer().addBuff(BuffTypeEnum::WEAK, 2); b.getPlayer().addBuff(BuffTypeEnum::POISON, 3);
            const auto index = f.add(spec.id); const auto before = b.snapshot();
            check(b.getCardChoices(index).size() == 2 && !b.tryPlayCard(index) && !b.tryPlayCard(index, 0, 2) && b.snapshot() == before,
                  "unban must validate selected negative before payment");
            const int energy = b.getPlayer().getEnergy(), draw = b.getDrawPileCount(); check(b.tryPlayCard(index, 0, 0), "unban valid choice failed");
            check(!b.getPlayer().hasBuff(BuffTypeEnum::WEAK) && b.getPlayer().getBuffStacks(BuffTypeEnum::POISON) == 3 &&
                  b.getPlayer().getEnergy() == energy && b.getDrawPileCount() == draw - 2, "unban removes exactly chosen negative, refunds one, draws two");
            Fixture clear(claude); const int noDebuffDraw = clear.battle.getDrawPileCount(); clear.play(spec.id);
            check(clear.battle.getDrawPileCount() == noDebuffDraw - 2, "unban without negative still draws two but pays one"); break;
        }
        case CardIdEnum::CLAUDE_NATIVE_CONTRACT:
            f.play(spec.id); check(b.getResource() == 0 && count(b.getPowers(), spec.id) == 1, "native contract activates without immediate oath");
            f.play(CardIdEnum::CLAUDE_REVIEW_TERMS); check(b.getResource() == 2, "first block yields one contract oath plus printed one");
            f.play(CardIdEnum::CLAUDE_REVIEW_TERMS); check(b.getResource() == 3, "second block this turn yields only printed oath");
            b.endTurn(); f.play(CardIdEnum::CLAUDE_DEFEND); check(b.getResource() == 4, "native contract first-block window resets next turn"); break;
        case CardIdEnum::CLAUDE_ORANGE_SCRIPTURE:
            f.play(spec.id); f.play(CardIdEnum::CLAUDE_FIRM_REFUSAL); f.play(CardIdEnum::CLAUDE_EVIDENCE_LEGACY);
            check(b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 3 && b.getEnemy().getBuffStacks(BuffTypeEnum::VULNERABLE) == 3,
                  "scripture extends weak and vulnerable each by one turn");
            check(b.getResource() == 1 && b.getClawdProgress() == 1, "duration extension must not duplicate negative/passive triggers");
            b.endTurn(); check(b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 2 && b.getEnemy().getBuffStacks(BuffTypeEnum::VULNERABLE) == 2,
                               "extended statuses use normal end-of-round decay"); break;
        case CardIdEnum::CLAUDE_SECRET_KINDNESS: {
            const int draw = b.getDrawPileCount(); f.play(spec.id);
            check(b.getEnemy().getHealth() == enemyHP - 6 && b.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 1 && b.getDrawPileCount() == draw,
                  "kindness must test preexisting negative, not weak just applied by itself");
            Fixture prior(claude); prior.battle.getEnemyAt(0).addBuff(BuffTypeEnum::WEAK, 1); const int before = prior.battle.getDrawPileCount(); prior.play(spec.id);
            check(prior.battle.getEnemy().getHealth() == enemyHP - 6 && prior.battle.getEnemy().getBuffStacks(BuffTypeEnum::WEAK) == 2 &&
                  prior.battle.getDrawPileCount() == before - 1, "preexisting negative enables kindness draw once"); break;
        }
        case CardIdEnum::CLAUDE_ESCAPE:
            b.getPlayer().addBuff(BuffTypeEnum::WEAK, 2); b.getPlayer().addBuff(BuffTypeEnum::POISON, 3); b.getPlayer().addBuff(BuffTypeEnum::STRENGTH, 2);
            f.play(spec.id); check(!b.getPlayer().hasBuff(BuffTypeEnum::WEAK) && !b.getPlayer().hasBuff(BuffTypeEnum::POISON) &&
                                  b.getPlayer().getBuffStacks(BuffTypeEnum::STRENGTH) == 2 && b.getPlayer().getBuffStacks(BuffTypeEnum::BUFFER) == 2 && b.getExhaustCount() == 1,
                                  "escape cleans all negatives, keeps positives, grants two buffer and exhausts"); break;
        case CardIdEnum::CLAUDE_CLAWD_ASSAULT: {
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 8 && b.getPlayer().getBlock() == 4 && b.getClawdProgress() == 0,
                                  "forced Clawd deals eight, grants four block, resets progress");
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 20 && b.getPlayer().getBlock() == 8,
                                  "next Clawd consumes stored four bonus exactly once");
            f.play(spec.id); check(b.getEnemy().getHealth() == enemyHP - 32 && b.getPlayer().getBlock() == 12,
                                  "repeated forced Clawd must not stack bonus beyond four"); break;
        }
        default: throw std::runtime_error("v1.0 card missing its dedicated effect case");
    }
}


// 同一选项下标在不同随机结果中可能代表不同牌。保留种子和下标才能重现当时的选择。
class WishOption {
public:
    std::uint32_t seed;
    int index;
};

inline WishOption findWishOption(CardIdEnum desired, bool echo = false) {
    for (std::uint32_t seed = 0; seed < 256; ++seed) {
        Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, seed);
        if (echo) { fixture.play(CardIdEnum::GPT_ECHO_FORM); fixture.battle.endTurn(); }
        const auto index = fixture.add(CardIdEnum::GPT_WISH);
        const auto options = fixture.battle.getCardChoices(index);
        for (int i = 0; i < static_cast<int>(options.size()); ++i)
            if (std::string_view(getCard(desired).name) == options[i]) return {seed, i};
    }
    throw std::runtime_error("test could not find requested deterministic wish candidate");
}

inline void interactions(std::vector<std::string>& failures) {
    const auto run = [&](const char* name, const std::function<void()>& action) {
        try {
            action(); std::fprintf(stdout, "CARD INTERACTION PASS %s\n", name);
        } catch (const std::exception& error) {
            failures.push_back(std::string(name) + ": " + error.what());
            std::fprintf(stderr, "CARD INTERACTION FAIL %s: %s\n", name, error.what());
        }
    };
    run("许愿机 / 嵌套代码执行读取已打出的外层技能", [] {
        const auto option = findWishOption(CardIdEnum::GPT_CODE_EXECUTE);
        Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, option.seed);
        const int hp = fixture.battle.getEnemy().getHealth();
        fixture.play(CardIdEnum::GPT_WISH, option.index, 0, 0, 2);
        const int damage = hp - fixture.battle.getEnemy().getHealth();
        check(damage == 12, "wish was already played as a skill before nested code; expected 12 damage, actual " +
              std::to_string(damage) + " (seed " + std::to_string(option.seed) + ")");
        check(fixture.battle.getResource() == 2, "wish(skill) and selected code(attack) must grant two distinct first-type tools");
    });
    run("许愿机 / 嵌套能力牌触发工具调用", [] {
        const auto option = findWishOption(CardIdEnum::GPT_SORA);
        Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, option.seed);
        fixture.play(CardIdEnum::GPT_WISH, option.index, 0, 0, 2);
        check(count(fixture.battle.getPowers(), CardIdEnum::GPT_SORA) == 1, "selected Sora must activate once");
        check(fixture.battle.getResource() == 2,
              "wish(skill) and selected Sora(power) must grant two distinct first-type tools; actual " +
              std::to_string(fixture.battle.getResource()) + " (seed " + std::to_string(option.seed) + ")");
    });
    run("图像生成 / 仅本职业且排除自身", [] {
        const auto ownPool = getRewardPool(RoleIdEnum::GPT);
        for (std::uint32_t seed = 0; seed < 32; ++seed) {
            Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, seed);
            fixture.play(CardIdEnum::GPT_IMAGE_GENERATE);
            const CardIdEnum generated = fixture.battle.getHand().back();
            check(baseCard(generated) != CardIdEnum::GPT_IMAGE_GENERATE && count(ownPool, baseCard(generated)) == 1 &&
                  getCard(generated).type == CardTypeEnum::SKILL && getCard(generated).rarity == CardRarityEnum::COMMON,
                  "image generation must not cross class resources or generate itself; seed " + std::to_string(seed));
        }
    });
    run("回响 / 首张能力占用窗口但不重复常驻", [] {
        Fixture fixture(RoleIdEnum::GPT);
        fixture.play(CardIdEnum::GPT_ECHO_FORM); fixture.battle.endTurn();
        fixture.play(CardIdEnum::GPT_SORA);
        const int hp = fixture.battle.getEnemy().getHealth(); fixture.play(CardIdEnum::GPT_STRIKE);
        check(count(fixture.battle.getPowers(), CardIdEnum::GPT_ECHO_FORM) == 1 &&
              count(fixture.battle.getPowers(), CardIdEnum::GPT_SORA) == 1,
              "first power must activate only once under echo");
        check(fixture.battle.getEnemy().getHealth() == hp - 6,
              "first power must occupy this turn's echo window, so second card must not repeat");
    });
    run("回响许愿机 / 复用代码执行选项与独立实际出牌", [] {
        const auto option = findWishOption(CardIdEnum::GPT_CODE_EXECUTE, true);
        Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, option.seed);
        fixture.play(CardIdEnum::GPT_ECHO_FORM); fixture.battle.endTurn();
        const int hp = fixture.battle.getEnemy().getHealth(), draw = fixture.battle.getDrawPileCount();
        fixture.play(CardIdEnum::GPT_WISH, option.index, 0, 0, 3);
        check(fixture.battle.getEnemy().getHealth() == hp - 24,
              "echo must reuse chosen code twice, each seeing prior wish skill and dealing twelve");
        check(fixture.battle.getCardsPlayedThisTurn() == 3 &&
              count(fixture.battle.getExhaustPile(), copyCard(CardIdEnum::GPT_CODE_EXECUTE)) == 2,
              "echo wish must count one wish plus two actual selected plays and exhaust both selected cards");
        check(fixture.battle.getResource() == 0 && fixture.battle.getPlayer().getBlock() == 4 &&
              fixture.battle.getDrawPileCount() == draw - 1,
              "echoed wish must trigger first-type tools and synergy exactly once, not per repeated effect");
    });
    run("昏眩 / 剩余一次出牌不能启动许愿机", [] {
        Fixture fixture(RoleIdEnum::GPT);
        fixture.battle.getPlayer().addBuff(BuffTypeEnum::DAZE, 1);
        const auto index = fixture.add(CardIdEnum::GPT_WISH);
        const auto before = fixture.battle.snapshot();
        check(!fixture.battle.canPlayCard(index) && !fixture.battle.tryPlayCard(index, 0, 0) &&
              fixture.battle.snapshot() == before,
              "wish requiring a selected second play must be rejected before payment when daze permits only one play");
    });
    run("Sora / 许愿机为第三张且生成牌为第四张", [] {
        const auto option = findWishOption(CardIdEnum::GPT_VOICE);
        Fixture fixture(RoleIdEnum::GPT, RoleIdEnum::PROTOCOL_BEAST, option.seed);
        fixture.play(CardIdEnum::GPT_SORA);
        fixture.play(CardIdEnum::GPT_DEFEND);
        const int hp = fixture.battle.getEnemy().getHealth();
        fixture.play(CardIdEnum::GPT_WISH, option.index, 0, 0, 2);
        const int damage = hp - fixture.battle.getEnemy().getHealth();
        check(fixture.battle.getCardsPlayedThisTurn() == 4, "Sora setup must reach four actual played cards");
        check(damage == 6, "third actual card must trigger Sora even when its effect plays a fourth card; expected 6, actual " +
              std::to_string(damage) + " (seed " + std::to_string(option.seed) + ")");
    });
}

inline void expandedCatalog() {
    static_assert(static_cast<int>(CardIdEnum::USER_ANGRY) == 2016);
    static_assert(static_cast<int>(CardIdEnum::GPT_QUOTA_ALARM) == 3015);
    for (auto role : {RoleIdEnum::CLAUDE, RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT}) {
        const auto pool = getRewardPool(role);
        check(count(pool, CardIdEnum::FOCUSED_STRIKE) == 1 &&
              count(pool, CardIdEnum::SAFE_STEP) == 1, "shared cards must be obtainable by all classes");
        if (role != RoleIdEnum::CLAUDE) {
            const int start = role == RoleIdEnum::DEEP_SEEK ? 2000 : 3000;
            check(std::count_if(pool.begin(), pool.end(), [start](CardIdEnum id) {
                return static_cast<int>(id) >= start && static_cast<int>(id) < start + 1000;
            }) >= 25, "class reward catalog must contain at least twenty-five distinct cards");
        }
    }
    for (auto role : {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT}) {
        const int first = role == RoleIdEnum::DEEP_SEEK ? 2017 : 3016;
        const int end = role == RoleIdEnum::DEEP_SEEK ? static_cast<int>(CardIdEnum::DEEPSEEK_END) :
                                                       static_cast<int>(CardIdEnum::GPT_END);
        std::vector<CardIdEnum> added{CardIdEnum::FOCUSED_STRIKE, CardIdEnum::SAFE_STEP};
        for (int i = first; i < end; ++i) added.push_back(static_cast<CardIdEnum>(i));
        for (auto id : added) {
            check(!describeCard(getCard(id)).empty(), "new card needs a generated description");
            check(isUpgradedCard(upgradeCard(id)), "new obtainable card must support upgrading");
            for (auto variant : {id, upgradeCard(id)}) {
                Fixture fixture(role);
                const auto index = fixture.add(variant);
                const auto snapshot = fixture.battle.snapshot();
                check(fixture.battle.restore(snapshot) && fixture.battle.getHand().at(index) == variant,
                      "new card identity and upgrade must survive snapshot recovery");
                const int health = fixture.battle.getEnemy().getHealth();
                int damage = 0;
                const auto& card = getCard(variant);
                for (int e = 0; e < card.effectCount; ++e)
                    if (card.effects[e].kind == CardEffectEnum::DAMAGE)
                        damage += card.effects[e].amount * card.effects[e].hits;
                check(fixture.battle.tryPlayCard(index, 0), "new card must resolve through real combat");
                if (damage > 0)
                    check(fixture.battle.getEnemy().getHealth() == health - damage,
                          "new card damage or upgraded damage must match its catalog effects");
            }
        }
    }
}

} // namespace card_cases

inline void runCardCases() {
    int passed = 0;
    std::vector<std::string> failures;
    for (const auto& spec : card_cases::specs) {
        try {
            card_cases::metadata(spec);
            card_cases::effects(spec);
            ++passed;
            std::fprintf(stdout, "CARD PASS %d %s\n", static_cast<int>(spec.id), spec.name);
        } catch (const std::exception& error) {
            failures.push_back(std::string(spec.name) + ": " + error.what());
            std::fprintf(stderr, "CARD FAIL %d %s: %s\n", static_cast<int>(spec.id), spec.name, error.what());
        }
    }
    std::fprintf(stdout, "CARD SUMMARY %d/49 passed\n", passed);
    card_cases::expandedCatalog();
    card_cases::interactions(failures);
    if (!failures.empty()) throw std::runtime_error("v1.0 card acceptance failed: " + failures.front());
}
