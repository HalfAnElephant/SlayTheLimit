#pragma once
// 战斗用例要同时观察角色、牌区和回合边界。同样的生命变化可能来自不同结算路径，只检查最终伤害会遗漏状态或费用错误。

#include "core/battle/Battle.h"
#include "CardCases.h"
#include "core/roles/enemies/root_kernel/TheLimitRole.h"
#include <algorithm>
#include <stdexcept>

inline void battleCheck(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

inline bool playAdded(Battle& battle, CardIdEnum id, int choice = -1, int target = 0) {
    const auto index = battle.getHand().size();
    battle.addCard(id, CardZoneEnum::HAND);
    battle.getPlayer().gainEnergy(10);
    return battle.tryPlayCard(index, target, choice);
}

inline void runBattleCases() {
    {
        Battle construct(RoleIdEnum::COMPUTE_CONSTRUCT);
        const auto initial = construct.snapshot();
        const auto hint = construct.intentHint(0);
        battleCheck(hint.find("力量 2 层") != std::string::npos && hint.find("伤害 +2") != std::string::npos &&
                    construct.snapshot() == initial, "hover explains strength without changing battle state");
        construct.endTurn();
        construct.getPlayer().addBuff(BuffTypeEnum::VULNERABLE, 1);
        const auto combo = construct.intentHint(0);
        battleCheck(combo.find("攻击 13 点") != std::string::npos && combo.find("力量 2 层") != std::string::npos,
                    "attack and buff include strength and incoming vulnerability");
        Battle vine(RoleIdEnum::THROTTLE_VINE);
        vine.endTurn();
        battleCheck(vine.intentHint(0).starts_with("攻击 8 点  ·  施加缠结 1 层\n"),
                    "attack and debuff share a headline above the explanation");
        Battle guard(RoleIdEnum::THROTTLE_ENFORCER);
        guard.getPlayer().addBuff(BuffTypeEnum::ARTIFACT, 1);
        const auto debuff = guard.intentHint(0);
        battleCheck(debuff.find("昏眩 1 层") != std::string::npos &&
                    debuff.find("1 张牌") != std::string::npos && debuff.find("人工制品") != std::string::npos,
                    "explain debuff, duration and artifact protection");
        Battle raptor(RoleIdEnum::PATROL_RAPTOR);
        raptor.endTurn();
        const auto multi = raptor.intentHint(0);
        battleCheck(multi.find("4×3") != std::string::npos && multi.find("\n共 12 点") != std::string::npos,
                    "show each hit and the damage total");
    }
    runCardCases();
    {
        using C = CardIdEnum;
        Battle battle(RoleIdEnum::THE_LIMIT, std::vector<C>(15, C::GPT_DEFEND), 1, 73, RoleIdEnum::GPT);
        battle.getEnemyAt(0).loseHealth(230);
        battle.endTurn();
        const auto& intent = battle.getEnemyAt(0).getCurrentIntent();
        battleCheck(intent.getValue() == 8 && intent.getHits() == 3, "opening film attack");
        battle.addCard(C::GPT_CATCH, CardZoneEnum::DRAW_PILE_TOP);
        auto& player = battle.getPlayer();
        battleCheck(playAdded(battle, C::GPT_QUOTA_ALARM) && player.getBlock() == 12 &&
                    battle.getHand().back() == C::GPT_CATCH, "opening film draws the second card");
        battleCheck(battle.tryPlayCard(battle.getHand().size() - 1) && player.getBlock() == 22 &&
                    player.getBuffStacks(BuffTypeEnum::BUFFER) == 1, "opening film shield");
        battle.endTurn();
        battleCheck(player.getHealth() == 1 && player.getBuffStacks(BuffTypeEnum::BUFFER) == 0,
                    "opening film buffer prevents the last two points of damage");
    }
    {
        using C = CardIdEnum;
        using B = BuffTypeEnum;
        card_cases::Fixture f(RoleIdEnum::DEEP_SEEK, EncounterIdEnum::PAIR_OF_NIBBITS);
        auto& battle = f.battle;
        const auto token = f.add(C::TOKEN_THROW);
        const auto agent = f.add(C::AGENT_EXECUTE);
        const auto sleep = f.add(C::DEEP_SLEEP);
        const auto defend = f.add(upgradeCard(C::ANALYZE_AND_DEFEND));
        f.energy(3);
        battle.getPlayer().addBuff(B::STRENGTH, 2);
        battle.getPlayer().addBuff(B::DEXTERITY, 2);
        battle.getPlayer().addBuff(B::FRAIL, 1);
        battle.getEnemyAt(1).addBuff(B::VULNERABLE, 1);
        const auto before = battle.snapshot();
        battleCheck(battle.describeHandCard(token, 0) == "造成 8 伤害" &&
                    battle.describeHandCard(token, 1) == "造成 12 伤害", "live damage follows selected enemy");
        battleCheck(battle.describeHandCard(agent, 1).find("9 伤害") != std::string::npos &&
                    battle.getCardChoices(agent, 1)[0].find("9 伤害") != std::string::npos &&
                    battle.getCardChoices(agent, 1)[1].find("4 缓存") != std::string::npos,
                    "agent branches share live damage and block");
        battleCheck(battle.describeHandCard(sleep).find("共 6") != std::string::npos &&
                    battle.describeHandCard(defend) == "获得 7 缓存" && battle.snapshot() == before,
                    "live previews include remaining energy and modified upgraded block without mutation");
        const int hp = battle.getEnemyAt(1).getHealth();
        battleCheck(battle.tryPlayCard(agent, 1, 0) && battle.getEnemyAt(1).getHealth() == hp - 9,
                    "agent preview agrees with actual hit");
    }
    {
        using C = CardIdEnum;
        card_cases::Fixture f(RoleIdEnum::GPT);
        auto& battle = f.battle;
        const auto index = f.add(C::GPT_CODE_EXECUTE);
        battleCheck(battle.describeHandCard(index).find("8 伤害") != std::string::npos,
                    "code initially shows base damage");
        f.play(C::GPT_DEFEND);
        battleCheck(battle.describeHandCard(index).find("12 伤害") != std::string::npos,
                    "code live text follows skill");
        const auto wish = f.add(C::GPT_WISH);
        const auto before = battle.snapshot();
        const auto options = battle.getChoiceCards(wish);
        const auto names = battle.getCardChoices(wish);
        battleCheck(options.size() == 3 && names.size() == 3 && before == battle.snapshot(),
                    "gallery preview does not advance RNG");
        for (std::size_t i = 0; i < options.size(); ++i)
            battleCheck(names[i] == getCard(options[i]).name, "choice artwork and rule order agree");
    }
    {
        using C = CardIdEnum;
        card_cases::Fixture f(RoleIdEnum::CLAUDE);
        const auto index = f.add(C::CLAUDE_CLAWD_ASSAULT);
        battleCheck(f.battle.describeHandCard(index).find("8 伤害") != std::string::npos, "Clawd preview");
        f.play(C::CLAUDE_CLAWD_ASSAULT);
        battleCheck(f.battle.describeHandCard(index).find("12 伤害") != std::string::npos,
                    "Clawd bonus reflected on next card");
    }
    for (RoleIdEnum role : {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT, RoleIdEnum::CLAUDE}) {
        const auto deck = Battle::createStarterDeck(role);
        battleCheck(deck.size() == 10, "role starter has ten cards");
        Battle battle(RoleIdEnum::PROTOCOL_BEAST, deck, createRole(role)->getHealth(), 72, role);
        battleCheck(battle.getPlayer().getId() == role, "chosen role reaches battle");
        for (CardIdEnum id : getRewardPool(role)) {
            const Card& original = getCard(id);
            battleCheck(original.rarity != CardRarityEnum::BASIC && original.rarity != CardRarityEnum::SPECIAL,
                        "reward pool excludes basic/generated/status cards");
            const Card& upgraded = getCard(upgradeCard(id));
            bool improved = upgraded.cost < original.cost;
            for (int e = 0; e < original.effectCount; ++e)
                improved |= upgraded.effects[e].amount != original.effects[e].amount ||
                            upgraded.effects[e].hits != original.effects[e].hits;
            battleCheck(improved, "every upgrade improves an implemented cost or effect");
            battleCheck(isUpgradedCard(upgradeCard(id)), "upgrade is persistent per card entry");
            battleCheck(!describeCard(upgraded).empty(), "all reward cards have effect text");
        }
    }
    {
        auto attacker = createRole(RoleIdEnum::DEEP_SEEK);
        auto target = createRole(RoleIdEnum::CLAUDE);
        attacker->addBuff(BuffTypeEnum::STRENGTH, 2);
        attacker->addBuff(BuffTypeEnum::WEAK, 1);
        target->addBuff(BuffTypeEnum::VULNERABLE, 1);
        target->addBlock(5);
        const int hp = target->getHealth();
        attacker->dealDamage(*target, 6);
        battleCheck(target->getHealth() == hp - 4, "strength weak vulnerable floor then block");
        target->addBuff(BuffTypeEnum::BUFFER, 2);
        target->loseHealth(10); target->takeDamage(10);
        battleCheck(target->getHealth() == hp - 4 && target->getBuffStacks(BuffTypeEnum::BUFFER) == 0,
                    "buffer consumes once for attack and direct quota loss");
        target->addBlock(10); target->loseHealth(3);
        battleCheck(target->getBlock() == 10 && target->getHealth() == hp - 7, "quota loss bypasses block");
        target->addBuff(BuffTypeEnum::BUFFER, 1); target->terminate();
        battleCheck(!target->isAlive(), "termination bypasses buffer");
    }
    {
        Battle deep(RoleIdEnum::PROTOCOL_BEAST, std::vector<CardIdEnum>(5, CardIdEnum::DEEP_THOUGHT), 72, 1, RoleIdEnum::DEEP_SEEK);
        battleCheck(deep.tryPlayCard(0) && deep.getResource() == 3, "first skill adds passive insight");
        battleCheck(deep.tryPlayCard(0) && deep.getResource() == 5, "second skill has no passive insight");
        const auto before = deep.snapshot();
        deep.addCard(CardIdEnum::AGENT_EXECUTE, CardZoneEnum::HAND);
        const auto index = deep.getHand().size() - 1;
        const auto noChoice = deep.snapshot();
        battleCheck(!deep.tryPlayCard(index) && deep.snapshot() == noChoice, "cancelled agent choice has no mutation");
        const int hp = deep.getEnemy().getHealth();
        battleCheck(deep.tryPlayCard(index, 0, 0) && deep.getEnemy().getHealth() == hp - 4, "agent attack selection");
        battleCheck(deep.getExhaustCount() == 1, "generated agent exhausts");
        battleCheck(deep.restore(before), "deep snapshot restores");
        battleCheck(playAdded(deep, CardIdEnum::DEEP_SLEEP), "delayed defense is playable");
        const int energy = deep.getPlayer().getEnergy();
        deep.endTurn();
        battleCheck(!deep.getLog().empty() && energy > 0, "delayed defense and turn have traceable log");
    }
    {
        Battle gpt(RoleIdEnum::PROTOCOL_BEAST, std::vector<CardIdEnum>(5, CardIdEnum::GPT_STRIKE), 78, 2, RoleIdEnum::GPT);
        gpt.getPlayer().gainEnergy(20);
        battleCheck(gpt.tryPlayCard(0) && gpt.getResource() == 1, "GPT first attack counts");
        battleCheck(gpt.tryPlayCard(0) && gpt.getResource() == 1, "GPT repeated attack does not count");
        battleCheck(playAdded(gpt, CardIdEnum::GPT_DEFEND) && gpt.getResource() == 2, "GPT first skill counts");
        battleCheck(playAdded(gpt, CardIdEnum::GPT_ECHO_FORM) && gpt.getResource() == 0,
                    "third type consumes three tools automatically");
        battleCheck(gpt.getPlayer().getBlock() == 9, "tool synergy grants block once");
        gpt.endTurn();
        const int hp = gpt.getEnemy().getHealth();
        battleCheck(playAdded(gpt, CardIdEnum::GPT_STRIKE) && gpt.getEnemy().getHealth() == hp - 12,
                    "echo executes first card effects twice without recursion");
    }
    {
        Battle claude(RoleIdEnum::PROTOCOL_BEAST, std::vector<CardIdEnum>(5, CardIdEnum::CLAUDE_STRIKE), 82, 3, RoleIdEnum::CLAUDE);
        claude.getEnemyAt(0).addBuff(BuffTypeEnum::ARTIFACT, 1);
        battleCheck(playAdded(claude, CardIdEnum::CLAUDE_POLITE_REFUSAL) && claude.getResource() == 1,
                    "artifact blocks passive oath, explicit card oath remains");
        battleCheck(playAdded(claude, CardIdEnum::CLAUDE_POLITE_REFUSAL) && claude.getResource() == 3,
                    "successful first debuff grants one passive and one explicit oath");
        battleCheck(playAdded(claude, CardIdEnum::CLAUDE_FIRM_REFUSAL) && claude.getResource() == 3,
                    "second successful debuff same turn does not grant passive oath");
        const int hp = claude.getEnemy().getHealth();
        battleCheck(playAdded(claude, CardIdEnum::CLAUDE_OATH_JUDGMENT) && claude.getResource() == 0 &&
                    claude.getEnemy().getHealth() == hp - 20, "oath judgment consumes at most three");
    }
    {
        Battle drain(RoleIdEnum::COMPUTE_PLUNDERER, std::vector<CardIdEnum>(10, CardIdEnum::TOKEN_THROW), 72, 4);
        drain.endTurn();
        battleCheck(drain.getPlayer().getEnergy() == 2, "enemy energy drain survives resetEnergy");
        Battle archive(RoleIdEnum::CURATOR, std::vector<CardIdEnum>(10, CardIdEnum::TOKEN_THROW), 72, 5);
        archive.endTurn();
        battleCheck(std::count(archive.getHand().begin(), archive.getHand().end(), CardIdEnum::WOUND) == 2,
                    "archive pollution reaches next hand");
        Battle root(RoleIdEnum::THE_LIMIT, std::vector<CardIdEnum>(10, CardIdEnum::TOKEN_THROW), 72, 6);
        root.getEnemyAt(0).loseHealth(230);
        const auto& enemy = static_cast<const TheLimitRole&>(root.getEnemyAt(0));
        battleCheck(enemy.getPhase() == 3 && enemy.describeMechanic().find("5") != std::string::npos,
                    "crossing two thresholds enters final countdown phase");
        root.getPlayer().addBuff(BuffTypeEnum::BUFFER, 100);
        for (int i = 0; i < 7 && !root.isOver(); ++i) root.endTurn();
        battleCheck(!root.getPlayer().isAlive(), "countdown eventually terminates despite buffer");
    }
    {
        Battle judge(RoleIdEnum::MEMORY_JUDGE, std::vector<CardIdEnum>(5, CardIdEnum::TOKEN_THROW), 72, 13);
        judge.getPlayer().gainEnergy(30);
        battleCheck(judge.tryPlayCard(0), "memory judge first attack");
        const auto state = judge.snapshot();
        const int hp = judge.getPlayer().getHealth();
        battleCheck(judge.tryPlayCard(0) && judge.getPlayer().getHealth() == hp - 6,
                    "repeated card type triggers memory retaliation");
        battleCheck(judge.restore(state), "memory judge move history restores");
        battleCheck(playAdded(judge, CardIdEnum::ANALYZE_AND_DEFEND) && judge.getPlayer().getHealth() == hp,
                    "alternating card types avoids memory retaliation");
        Battle safe(RoleIdEnum::PROTOCOL_BEAST, std::vector<CardIdEnum>(5, CardIdEnum::CLAUDE_STRIKE), 82, 14, RoleIdEnum::CLAUDE);
        safe.getPlayer().addBuff(BuffTypeEnum::BUFFER, 50);
        for (int turn = 0; turn < 3; ++turn) {
            battleCheck(playAdded(safe, CardIdEnum::CLAUDE_FIRM_REFUSAL), "Claude debuff builds Clawd progress");
            if (turn < 2) safe.endTurn();
        }
        battleCheck(safe.getPlayer().getBlock() == 4, "three successful-turn debuffs trigger Clawd block");
        bool clawdLogged = false;
        for (const auto& line : safe.getLog()) clawdLogged |= line.find("Clawd 钳击") != std::string::npos;
        battleCheck(clawdLogged, "Clawd trigger has a battle log");
    }
    // Every enemy's random move history, summons, phase and buffs must survive an in-place restore.
    for (int n = 0; n < getMonsterCount(); ++n) {
        const auto id = static_cast<RoleIdEnum>(getMonsterAt(n).id);
        Battle source(id, std::vector<CardIdEnum>(10, CardIdEnum::CLAUDE_DEFEND), 72, 41);
        source.getPlayer().addBuff(BuffTypeEnum::BUFFER, 100);
        for (int turn = 0; turn < 3; ++turn) {
            const auto state = source.snapshot();
            Battle restored(id, {CardIdEnum::TOKEN_THROW}, 1, 999);
            battleCheck(restored.restore(state), "every enemy snapshot validates");
            battleCheck(restored.snapshot() == state, "battle round trip preserves complete state");
            const auto unchanged = restored.snapshot();
            battleCheck(!restored.restore(state + "garbage") && restored.snapshot() == unchanged,
                        "invalid snapshot is rejected without state mutation");
            source.endTurn(); restored.endTurn();
            battleCheck(source.snapshot() == restored.snapshot(), "post-restore random sequence remains identical");
        }
    }
}
