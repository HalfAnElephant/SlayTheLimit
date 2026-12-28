#include <algorithm>
// 独立进程直接调用规则层。集中报告断言失败信息，使 CTest 能根据进程状态发现错误，同时留下定位具体规则的线索。
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "core/battle/Battle.h"
#include "core/DuoGame.h"
#include "core/roles/enemies/prompt_gateway/KinFollowerRole.h"
#include "core/roles/enemies/prompt_gateway/KinPriestRole.h"
#include "core/route/EncounterDirector.h"

void require(bool condition, std::string_view message) {
    if (!condition) {
        // 未捕获的异常在 Windows 上只会给出一个退出码，
        // 打一行到 stderr 才能看出是哪条断言挂了。
        std::fprintf(stderr, "FAILED: %s\n", message.data());
        throw std::runtime_error(message.data());
    }
}

#include "BattleCases.h"
#include "RouteCases.h"
#include "ChapterCases.h"

void testDuo() {
    using Action = DuoGame::ActionEnum;
    using Phase = DuoGame::PhaseEnum;
    DuoGame host, guest;
    host.start(false, 42);
    auto move = [&](int seat, Action action, int index = 0, int target = 0) {
        require(host.apply(seat, DuoGame::command(action, index, target)), "valid duo command");
        require(guest.sync(host.state()) && guest.sync(host.state()), "idempotent duo sync");
        require(guest.phase == host.phase && guest.stage == host.stage, "matching phase");
        if (host.leader) for (int i : {0, 1}) {
            require(guest.players[i]->snapshot() == host.players[i]->snapshot() &&
                    guest.players[i]->isReady() == host.players[i]->isReady(), "matching duo players");
        }
    };
    require(!guest.sync("bad") && !host.apply(1, 0x81000000u) &&
            !host.apply(1, DuoGame::command(Action::ROLE, 3)), "reject invalid seat and role");
    move(1, Action::ROLE, 2);
    move(1, Action::READY);
    require(!host.locked[0] && host.roles[0] == 0 && host.roles[1] == 2 &&
            !host.apply(1, DuoGame::command(Action::ROLE, 0)), "independent role locks");
    move(0, Action::READY);
    move(1, Action::END_TURN);
    require(!host.players[0]->isReady() && !host.apply(1, DuoGame::command(Action::PLAY)),
            "ending guest turn does not end host turn");
    move(1, Action::END_TURN);
    for (int turn = 0; turn < 20 && host.phase == Phase::FIGHT; ++turn) {
        for (int seat : {0, 1}) {
            auto& battle = *host.players[seat];
            while (host.phase == Phase::FIGHT) {
                int i = 0;
                while (i < static_cast<int>(battle.getHand().size()) &&
                       (!battle.canPlayCard(i) || !battle.cardNeedsTarget(i) || battle.getCardChoiceCount(i))) ++i;
                if (i == static_cast<int>(battle.getHand().size())) break;
                int enemy = 0;
                while (!battle.getEnemyAt(enemy).isAlive()) ++enemy;
                move(seat, Action::PLAY, i, enemy);
            }
            if (host.phase != Phase::FIGHT) break;
            move(seat, Action::END_TURN);
        }
    }
    require(host.phase == Phase::REWARD, "expedition reaches reward");
    move(1, Action::REWARD, 1);
    require(!host.locked[0] && !host.apply(1, DuoGame::command(Action::REWARD)), "no double reward");
    move(0, Action::REWARD);
    DuoGame reconnect;
    require(host.stage == 1 && reconnect.sync(host.state()) &&
            reconnect.runs[1].deck == host.runs[1].deck &&
            reconnect.players[1]->snapshot() == host.players[1]->snapshot(), "resume expedition");
    require(!reconnect.sync(host.state() + "x"), "reject truncated command");
}

int main() {
    testDuo();
    runBattleCases();
    runRouteCases();
    runChapterCases();
    for (const auto roleId : {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT,
                              RoleIdEnum::CLAUDE, RoleIdEnum::BIT_NIBBLER,
                              RoleIdEnum::REQUEST_NOISE_SWARM}) {
        const auto role = createRole(roleId);
        require(role->getId() == roleId, "factory returned the wrong role");
        require((role->asPlayer() != nullptr) == (static_cast<int>(roleId) < 100),
                "wrong player conversion");
    }

    auto role = createRole(RoleIdEnum::DEEP_SEEK);
    auto* player = role->asPlayer();
    require(player && player->getEnergy() == 3, "initial energy");
    require(!player->spendEnergy(-1) && !player->spendEnergy(4), "invalid energy spend");
    require(player->spendEnergy(1) && player->getEnergy() == 2, "energy spend");
    player->resetEnergy();
    require(player->getEnergy() == 3, "energy reset");
    const int health = role->getHealth();
    role->addBlock(5);
    role->takeDamage(8);
    require(role->getBlock() == 0 && role->getHealth() == health - 3, "block absorption");

    Battle battle;
    require(battle.getHand().size() == Battle::CARDS_PER_TURN, "initial draw");
    require(!battle.tryPlayCard(battle.getHand().size()), "invalid hand index");
    // 卡牌现在由「效果数组」组成，读第一条效果的类型即可。
    // （Battle 不再提供 getCardEffect，直接从卡表拿 Card 更直接。）
    const Card& openingCard = getCard(battle.getHand()[0]);
    const CardEffectEnum effect = openingCard.effectCount > 0
                                      ? openingCard.effects[0].kind
                                      : CardEffectEnum::NOTHING;
    const int enemyHealth = battle.getEnemy().getHealth();
    require(battle.getEnemyIntent().getKind() == Intent::IntentTypeEnum::ATTACK &&
            battle.getEnemyIntent().getValue() == 12, "bit nibbler attack preview");
    require(battle.tryPlayCard(0), "play a card");
    require(battle.getPlayer().getEnergy() == 3 - openingCard.cost,
            "card energy cost");
    if (effect == CardEffectEnum::DAMAGE) {
        require(battle.getEnemy().getHealth() == enemyHealth - openingCard.effects[0].amount,
                "card damage");
    } else {
        require(battle.getPlayer().getBlock() == 5, "card block");
    }
    battle.endTurn();
    require(battle.getPlayer().getHealth() == (effect == CardEffectEnum::DAMAGE ? 60 : 65),
            "enemy attack respects player block");
    require(battle.getHand().size() == Battle::CARDS_PER_TURN, "discard, reshuffle and draw");
    require(battle.getPlayer().getEnergy() == 3, "next turn energy");
    require(battle.getEnemyIntent().getValue() == 6 &&
            battle.getEnemyIntent().getBlock() == 5, "turn two attack and block preview");
    battle.endTurn();
    require(battle.getEnemy().getBlock() == 5, "enemy block resolves");
    for (int turn = 0; turn < 16 && !battle.isOver(); ++turn) {
        battle.endTurn();
    }
    require(battle.isOver() && !battle.getPlayer().isAlive(), "battle defeat");
    require(!battle.tryPlayCard(0), "cannot play after battle");

    Battle victory(RoleIdEnum::REQUEST_NOISE_SWARM, {CardIdEnum::TOKEN_THROW}, 72);
    for (int turn = 0; turn < 12 && !victory.isOver(); ++turn) {
        for (std::size_t index = 0; index < victory.getHand().size() && !victory.isOver();) {
            const Card& card = getCard(victory.getHand()[index]);
            const bool isDamage = card.effectCount > 0 &&
                                  card.effects[0].kind == CardEffectEnum::DAMAGE;
            if (!isDamage || !victory.tryPlayCard(index)) {
                ++index;
            }
        }
        victory.endTurn();
    }
    require(victory.isOver() && !victory.getEnemy().isAlive(), "battle victory");
    require(!victory.tryPlayCard(0), "cannot play after victory");

    Battle slime(RoleIdEnum::CACHE_SLIME_M, {CardIdEnum::TOKEN_THROW}, 72);
    slime.endTurn();
    const auto slimeCard = std::find(slime.getHand().begin(), slime.getHand().end(),
                                    CardIdEnum::SLIME);
    require(slimeCard != slime.getHand().end(), "slime is added and drawn");
    require(slime.tryPlayCard(slimeCard - slime.getHand().begin()) &&
            slime.getPlayer().getEnergy() == 2, "slime can be played");

    // 晕眩：0 费、不可打出、虚无。三条缺一不可——
    // 少一条它就会变成能打的牌，或者永久占住手牌位。
    const Card& dizzy = getCard(CardIdEnum::DIZZY);
    require(dizzy.cost == 0, "dizzy costs nothing");
    require(dizzy.type == CardTypeEnum::STATUS, "dizzy is a status card");
    require(dizzy.keywords.contains(CardKeywordEnum::UNPLAYABLE),
            "dizzy cannot be played");
    require(dizzy.keywords.contains(CardKeywordEnum::ETHEREAL),
            "dizzy is ethereal");

    // 虚无要真的生效：回合结束时它必须进消耗堆，而不是弃牌堆。
    Battle dizzyBattle;
    dizzyBattle.addCard(CardIdEnum::DIZZY, CardZoneEnum::HAND, 1);
    const int exhaustBefore = dizzyBattle.getExhaustCount();
    dizzyBattle.endTurn();
    require(dizzyBattle.getExhaustCount() == exhaustBefore + 1,
            "dizzy is exhausted when the turn ends");

    auto anotherRole = createRole(RoleIdEnum::GPT);
    // 战场自己持有敌人容器：造怪、摆位都走它，不再手搭 vector。
    // 随机源在构造时就定下来，和正式流程一致。
    std::mt19937 random{42};
    std::vector<CardIdEnum> fieldDiscard;
    BattleField field{*player, random, fieldDiscard};
    field.addPlayer(*anotherRole->asPlayer());
    auto& swarm = field.addEnemy(RoleIdEnum::REQUEST_NOISE_SWARM, 0);
    // 造怪时会用战场随机源掷额度，所以基线要在摆场之后取：
    // 这条断言要验的是「起手招式本身不消耗随机数」，不是摆场不消耗。
    const std::mt19937 afterSpawn = random;
    swarm.rollIntent(field, 0);
    swarm.takeTurn(field);
    require(player->getHealth() == health - 6 && anotherRole->getHealth() == anotherRole->getMaxHealth() - 3,
            "attack reaches all living players");
    require(swarm.getCurrentIntent().isNone(), "executed intent clears");
    Intent::defend(6, 1).execute(swarm, field);
    require(swarm.getBlock() == 0, "missing defense target receives no fallback block");

    player->addBuff(BuffTypeEnum::FRAIL, 1);
    Intent::attackAndDebuff(1, BuffTypeEnum::FRAIL, 1).execute(swarm, field);
    Intent::debuffPlayers(BuffTypeEnum::FRAIL, 1).execute(swarm, field);
    player->decayBuffs();
    anotherRole->decayBuffs();
    require(player->getBuffStacks(BuffTypeEnum::FRAIL) == 2, "old frail stack decays");
    require(anotherRole->getBuffStacks(BuffTypeEnum::FRAIL) == 2, "new frail stacks stay");
    player->decayBuffs();
    require(player->getBuffStacks(BuffTypeEnum::FRAIL) == 1, "frail resumes decay");

    const int huge = std::numeric_limits<int>::max();
    player->addBuff(BuffTypeEnum::STRENGTH, huge);
    require(player->getBuffStacks(BuffTypeEnum::STRENGTH) == MAX_BUFF_STACKS,
            "first application caps stacks");
    player->addBuff(BuffTypeEnum::STRENGTH, huge);
    require(player->getBuffStacks(BuffTypeEnum::STRENGTH) == MAX_BUFF_STACKS,
            "restacking caps stacks without overflow");

    swarm.rollIntent(field, 1);
    require(swarm.getCurrentIntent().getValue() == 2 &&
            swarm.getCurrentIntent().getHits() == 3, "middle swarm opens with 2 x 3");
    const std::mt19937 untouched = afterSpawn;
    require(random == untouched, "opening whirlwind does not roll RNG");

    swarm.loseHealth(swarm.getHealth() - 1);
    player->addBuff(BuffTypeEnum::THORNS, 2);
    player->addBuff(BuffTypeEnum::VULNERABLE, 1);
    const int playerHealth = player->getHealth();
    const int otherHealth = anotherRole->getHealth();
    swarm.takeTurn(field);
    require(!swarm.isAlive() && player->getHealth() == playerHealth - 3 &&
            anotherRole->getHealth() == otherHealth, "thorns interrupts remaining hits");

    // ================= 遭遇表 =================
    // 表里每一项都要能摆上场：编队非空、站位从 0 连续、每只怪都造得出来。
    for (int i = 0; i < getEncounterCount(); ++i) {
        const EncounterInfo& info = getEncounterAt(i);
        require(info.name != nullptr && info.name[0] != '\0',
                "encounter has a name");
        std::mt19937 tableRandom{static_cast<std::uint32_t>(i)};
        const std::vector<EnemySlot> slots = resolveEncounter(info, tableRandom);
        require(!slots.empty(), "encounter has a formation");
        for (std::size_t slot = 0; slot < slots.size(); ++slot) {
            require(slots[slot].position == static_cast<int>(slot),
                    "slot positions start at zero and are contiguous");
            const auto monster = createRole(toRoleId(slots[slot].monster));
            require(monster && monster->asEnemy() != nullptr,
                    "every slot monster can be created");
        }
    }

    // 池子里登记的遭遇必须都在表里，否则抽到就会抛异常。
    for (const auto pool : {getWeakPool(), getStrongPool(), getElitePool(),
                            getBossPool()}) {
        require(!pool.empty(), "pool is not empty");
        for (const EncounterIdEnum id : pool) {
            require(getEncounter(id).id == id, "pool entry exists in the table");
        }
    }
    require(getWeakPool().size() == 4, "weak pool mirrors the original four");
    require(getStrongPool().size() == 12, "strong pool is complete");
    require(getBossPool().size() == 3, "boss pool is complete");

    // 抽签袋：不放回，抽空了才重置。
    {
        std::mt19937 bagRandom{99};
        EncounterBag strongBag(getStrongPool(), bagRandom);
        std::vector<EncounterIdEnum> seen;
        for (std::size_t i = 0; i < getStrongPool().size(); ++i) {
            seen.push_back(strongBag.draw());
        }
        std::sort(seen.begin(), seen.end());
        require(std::unique(seen.begin(), seen.end()) == seen.end(),
                "strong pool drains without repeats");
        require(strongBag.getRemaining() == 0, "bag is empty after a full drain");
    }
    {
        // 三个候选抽四轮：前三轮必然互不相同，第四次开始新一轮。
        std::array<EncounterIdEnum, 3> pool{EncounterIdEnum::INKLETS,
                                            EncounterIdEnum::MAWLER,
                                            EncounterIdEnum::PAIR_OF_NIBBITS};
        std::mt19937 bagRandom{5};
        EncounterBag bag(pool, bagRandom);
        const EncounterIdEnum first = bag.draw();
        const EncounterIdEnum second = bag.draw();
        const EncounterIdEnum third = bag.draw();
        require(first != second && second != third && first != third,
                "small bag drains without repeats");
        require(bag.draw() != third, "refilled bag avoids the last draw");
    }

    // 出怪调度：前 3 场走弱池且不重复，第 4 场起走强池；同种子可复现。
    {
        EncounterDirector director{20261203};
        std::vector<EncounterIdEnum> opening;
        const auto weak = getWeakPool();
        for (int i = 0; i < 3; ++i) {
            const EncounterIdEnum picked = director.nextCombat();
            require(std::find(weak.begin(), weak.end(), picked) != weak.end(),
                    "first three combats come from the weak pool");
            require(std::find(opening.begin(), opening.end(), picked) ==
                        opening.end(),
                    "weak pool draws without replacement");
            opening.push_back(picked);
        }
        require(director.getRemainingWeakCombats() == 0,
                "weak combats are used up after three fights");
        const auto strong = getStrongPool();
        require(std::find(strong.begin(), strong.end(), director.nextCombat()) !=
                    strong.end(),
                "fourth combat comes from the strong pool");

        EncounterDirector replay{20261203};
        for (const EncounterIdEnum expected : opening) {
            require(replay.nextCombat() == expected,
                    "same seed replays the same opening");
        }

        // 进新的一章：只重置弱池计数和本章 Boss，不重新播种。
        director.startChapter();
        require(director.getRemainingWeakCombats() == 3,
                "a new chapter restarts the weak pool counter");

        // Boss 由 startChapter() 决定，同种子同结果。
        EncounterDirector bossA{424242};
        EncounterDirector bossB{424242};
        bossA.startChapter();
        bossB.startChapter();
        require(bossA.getBoss() == bossB.getBoss(),
                "same seed picks the same boss");
    }

    // 同一随机源先决定编队，再依站位生成敌人的生命上限。
    {
        const std::vector<CardIdEnum> deck{CardIdEnum::CLAUDE_STRIKE};
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const auto encounter = EncounterIdEnum::RUBY_RAIDERS;
        for (std::uint32_t seed : {1u, 42u, 777u, 12345u}) {
            std::mt19937 singleRandom{seed};
            const auto enemyId = RoleIdEnum::BIT_NIBBLER;
            const Battle single{enemyId, deck, fullHealth, seed};
            require(single.getEnemy().getMaxHealth() ==
                        createRole(enemyId, singleRandom)->getMaxHealth(),
                    "battle seed controls single-enemy health");

            std::mt19937 encounterRandom{seed};
            const auto slots = resolveEncounter(getEncounter(encounter), encounterRandom);
            const Battle group{encounter, deck, fullHealth, seed};
            for (const EnemySlot& slot : slots) {
                const auto expected = createRole(toRoleId(slot.monster), encounterRandom);
                const auto& actual = group.getEnemyAt(slot.position);
                require(actual.getId() == expected->getId() &&
                            actual.getMaxHealth() == expected->getMaxHealth(),
                        "battle seed controls formation and enemy health");
            }
        }
    }

    // ================= 1002 同源集群 =================
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        Battle kindred{EncounterIdEnum::THE_KINDRED, Battle::createStarterDeck(),
                       fullHealth, 12345};
        require(kindred.getEnemyCount() == 3, "kindred fields three enemies");
        require(kindred.getEnemyPosition(0) == 0 &&
                    kindred.getEnemyPosition(1) == 1 &&
                    kindred.getEnemyPosition(2) == 2,
                "kindred positions are 0/1/2");
        require(kindred.getEnemyAt(0).getId() == RoleIdEnum::KIN_PRIEST,
                "the priest holds the main slot");
        require(kindred.getEnemyAt(0).getMaxHealth() == KinPriestRole::MAX_HEALTH,
                "the priest has a fixed boss health pool");
        for (int i = 1; i < 3; ++i) {
            require(kindred.getEnemyAt(i).getId() == RoleIdEnum::KIN_FOLLOWER,
                    "the followers fill the side slots");
            require(kindred.getEnemyAt(i).isMinion(), "followers are minions");
            const int health = kindred.getEnemyAt(i).getMaxHealth();
            require(health >= KinFollowerRole::MIN_MAX_HEALTH &&
                        health <= KinFollowerRole::MAX_MAX_HEALTH,
                    "follower health is rolled inside its range");
        }

        // 第一回合：神官放脆弱法球，信徒放快斩。
        require(kindred.getEnemyAt(0).getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK_AND_DEBUFF,
                "the priest opens with a debuff orb");
        require(kindred.getEnemyAt(1).getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK,
                "a follower opens with a quick slash");

        // 杀光信徒不结束战斗——神官还站着。
        for (int i = 1; i < 3; ++i) {
            kindred.getEnemyAt(i).loseHealth(kindred.getEnemyAt(i).getHealth());
            require(!kindred.getEnemyAt(i).isAlive(), "follower is dead");
        }
        require(!kindred.isOver(), "killing the minions does not win the fight");

        // 神官倒下立刻结束，哪怕还有爪牙活着也一样。
        kindred.getEnemyAt(0).loseHealth(kindred.getEnemyAt(0).getHealth());
        require(kindred.isOver(), "killing the priest wins even with minions up");
    }

    // 多怪战斗：伤害只落在指定目标身上。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(2, CardIdEnum::CLAUDE_STRIKE);
        Battle pair{EncounterIdEnum::PAIR_OF_NIBBITS, deck, fullHealth, 777};
        require(pair.getEnemyCount() == 2, "pair fields two nibblers");
        const int firstHealth = pair.getEnemyAt(0).getHealth();
        const int secondHealth = pair.getEnemyAt(1).getHealth();
        require(pair.tryPlayCard(0, 1), "attack the second nibbler");
        require(pair.getEnemyAt(0).getHealth() == firstHealth,
                "the untargeted enemy is untouched");
        require(pair.getEnemyAt(1).getHealth() < secondHealth ||
                    pair.getEnemyAt(1).getBlock() > 0,
                "the targeted enemy takes the hit");
        require(!pair.tryPlayCard(0, 5), "out of range target is rejected");
    }

    // 幻觉菌主：第 1 回合召唤幻觉之眼，之后在重击 / 头槌之间分支。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(3, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::HALLUCINATION_FOGCAP, deck, fullHealth, 2024};

        require(battle.getEnemyCount() == 1, "fogcap enters alone");
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::SUMMON,
                "fogcap opens with spore summon");

        // 召唤发生在玩家回合结束时。这一回合眼还没有意图，所以没人出手。
        battle.endTurn();
        require(battle.getEnemyCount() == 2, "the summoned eye joins the field");
        require(battle.getPlayer().getHealth() == fullHealth,
                "nothing attacks on the summon turn");
        require(battle.getEnemyAt(1).isMinion(), "the eye counts as a minion");

        // 新回合开始后，两只怪都拿到了意图。
        require(battle.getEnemyAt(0).getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK_AND_BUFF,
                "after summoning the fogcap opens with a heavy hit");
        require(battle.getEnemyAt(1).getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ADD_CARD,
                "the eye always pins with dizzy cards");

        // 爪牙不构成胜利条件：把它打死，战斗还得继续。
        Enemy& eye = battle.getEnemyAt(1);
        // 死前挂点东西，验证复活是「重新构造」而不是「带着伤站起来」。
        eye.addBuff(BuffTypeEnum::VULNERABLE, 2);
        eye.addBlock(5);
        eye.loseHealth(eye.getHealth());
        require(!eye.isAlive(), "the eye can be killed");
        require(!battle.isOver(), "killing the minion does not end the fight");

        // 幻象：下一个回合开始满血复活。
        battle.endTurn();
        require(battle.getEnemyAt(1).isAlive(), "the eye revives");
        require(battle.getEnemyAt(1).getHealth() ==
                    battle.getEnemyAt(1).getMaxHealth(),
                "the eye revives at full health");
        // 死亡期间不走 decayBuffs，所以这些状态必须由 revive 主动清掉。
        require(!battle.getEnemyAt(1).hasBuff(BuffTypeEnum::VULNERABLE),
                "revive clears debuffs");
        require(battle.getEnemyAt(1).getBlock() == 0, "revive clears block");
    }

    // 眩晕意图：蠕虫进程出场就带着它，结算时什么都不做，并且只用一次。
    {
        auto sleeper = createRole(RoleIdEnum::DEEP_SEEK);
        BasePlayerRole* sleeperPlayer = sleeper->asPlayer();
        std::mt19937 sleeperRandom{7};
        std::vector<CardIdEnum> sleeperDiscard;
        BattleField field{*sleeperPlayer, sleeperRandom, sleeperDiscard};

        // addEnemy 不掷意图，所以这里看到的就是构造函数里设的那一份。
        Enemy& wriggler = field.addEnemy(RoleIdEnum::WRIGGLER_PROCESS, 0);
        require(wriggler.getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::STUN,
                "the wriggler is born stunned");
        require(wriggler.getCurrentIntent().describe().find("眩晕") !=
                    std::string::npos,
                "the stun is described for the HUD");

        // 结算一次：玩家不该掉血，意图被消耗掉。
        const int beforeStun = sleeperPlayer->getHealth();
        wriggler.takeTurn(field);
        require(sleeperPlayer->getHealth() == beforeStun,
                "a stunned unit does nothing");
        require(wriggler.getCurrentIntent().isNone(), "the stun is used up");

        // 站位奇偶决定起手：0 号位先咬，1 号位先扭。
        Enemy& wriggler2 = field.addEnemy(RoleIdEnum::WRIGGLER_PROCESS, 1);
        wriggler.rollIntent(field, 0);
        wriggler2.rollIntent(field, 1);
        require(wriggler.getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK,
                "slot 0 opens with a bite");
        require(wriggler2.getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::ADD_CARD_AND_BUFF,
                "slot 1 opens with wriggle");
    }

    // 出牌计数：本回合数和整场累计分开记，回合切换只清前者。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{RoleIdEnum::BIT_NIBBLER, deck, fullHealth, 31};

        require(battle.getCardsPlayedThisTurn() == 0,
                "turn counter starts at zero");
        require(battle.getCardsPlayedTotal() == 0,
                "total counter starts at zero");

        require(battle.tryPlayCard(0, 0), "first card is played");
        require(battle.getCardsPlayedThisTurn() == 1,
                "turn counter follows the play");
        require(battle.getCardsPlayedTotal() == 1,
                "total counter follows the play");

        require(battle.tryPlayCard(0, 0), "second card is played");
        require(battle.getCardsPlayedThisTurn() == 2, "turn counter counts up");
        require(battle.getCardsPlayedTotal() == 2, "total counter counts up");

        // 新回合：本回合数归零，整场累计接着走。
        battle.endTurn();
        require(battle.getCardsPlayedThisTurn() == 0,
                "a new turn resets the turn counter");
        require(battle.getCardsPlayedTotal() == 2,
                "the total counter survives the turn");

        require(battle.tryPlayCard(0, 0), "a card in the next turn is played");
        require(battle.getCardsPlayedThisTurn() == 1,
                "turn counter restarts from one");
        require(battle.getCardsPlayedTotal() == 3, "total keeps accumulating");
    }

    // 遗留巨像：沉睡 → 苏醒 → 斩击 三拍开场。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::LEGACY_COLOSSUS, deck, fullHealth, 5};

        require(battle.getEnemyCount() == 1, "the colossus enters alone");
        require(battle.getEnemyAt(0).getMaxHealth() == 127,
                "the colossus has a fixed 127 hp");

        // 第 1 回合：沉睡。文案要和眩晕区分开。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::STUN,
                "the colossus sleeps on turn 1");
        require(battle.getEnemyIntent().describe().find("沉睡") !=
                    std::string::npos,
                "the HUD says sleep, not stun");

        const int before = battle.getPlayer().getHealth();
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before,
                "sleeping deals no damage");
        require(battle.getEnemyAt(0).getBuffStacks(BuffTypeEnum::STRENGTH) == 0,
                "strength only arrives with the awakening");

        // 第 2 回合：苏醒。涨 10 点力量，本回合仍然不攻击。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::BUFF,
                "turn 2 is the awakening buff");
        battle.endTurn();
        require(battle.getEnemyAt(0).getBuffStacks(BuffTypeEnum::STRENGTH) == 10,
                "it wakes up with 10 strength");
        require(battle.getPlayer().getHealth() == before,
                "awakening deals no damage");

        // 第 3 回合起：斩击。13 基础 + 10 力量 = 23。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK,
                "turn 3 is a slash");
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before - 23,
                "slash hits for 23 with the strength bonus");
    }

    // 缓慢：本回合每打出一张牌，巨像受到的攻击伤害 +10%。
    // 层数直接就是百分点，所以打两张是 20 层。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::LEGACY_COLOSSUS, deck, fullHealth, 5};
        Enemy& colossus = battle.getEnemyAt(0);

        // 一张牌都没打：10 点就是 10 点，也不该有缓慢图标。
        colossus.takeDamage(10);
        require(colossus.getHealth() == 127 - 10, "no cards, no slow bonus");
        require(!colossus.hasBuff(BuffTypeEnum::SLOW),
                "slow is not shown before any card");

        // 打两张：10 + 10 = 20 层，也就是 +20%。
        require(battle.tryPlayCard(0, 0), "first card is played");
        require(colossus.getBuffStacks(BuffTypeEnum::SLOW) == 10,
                "one card is ten percent");
        require(battle.tryPlayCard(0, 0), "second card is played");
        require(colossus.getBuffStacks(BuffTypeEnum::SLOW) == 20,
                "two cards are twenty percent");

        // 10 点 × 1.2 = 12 点。
        const int hp = colossus.getHealth();
        colossus.takeDamage(10);
        require(colossus.getHealth() == hp - 12,
                "twenty percent turns 10 into 12");

        // 新回合归零：缓慢是「本回合」的加成，不该带到下一回合。
        battle.endTurn();
        require(!colossus.hasBuff(BuffTypeEnum::SLOW),
                "a new turn clears the slow bonus");
    }

    // 协议巨兽：跺地 → 横冲直撞 → 打到阈值以下当场转阶段。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::PROTOCOL_BEAST, deck, fullHealth, 11};
        Enemy& beast = battle.getEnemyAt(0);

        require(beast.getMaxHealth() == 252, "the beast has 252 hp");

        // 第 1 回合：跺地，立起闸门，不打人。
        const int before = battle.getPlayer().getHealth();
        battle.endTurn();
        require(beast.getBuffStacks(BuffTypeEnum::CRASH) == 150,
                "stamp raises the crash gate");
        require(battle.getPlayer().getHealth() == before,
                "stamp deals no damage");

        // 第 2 回合：横冲直撞，18 伤害 + 2 力量。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK_AND_BUFF,
                "turn 2 is a plow");
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before - 18,
                "plow hits for 18");
        require(beast.getBuffStacks(BuffTypeEnum::STRENGTH) == 2,
                "plow adds 2 strength");

        // 打到阈值以下：当场转阶段，不用等到下个回合。
        beast.loseHealth(beast.getHealth() - 140);  // 压到 140 <= 150
        require(beast.getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::STUN,
                "crossing the gate stuns it right away");
        require(beast.getBuffStacks(BuffTypeEnum::STRENGTH) == 0,
                "phase two clears the strength");
        require(!beast.hasBuff(BuffTypeEnum::CRASH),
                "the crash gate is gone");

        // 这一回合它真的不动。
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before - 18,
                "the stun cancels its action");

        // 阶段二第一拍：野兽咆哮，给玩家上昏眩。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::BUFF,
                "phase two opens with the roar");
        require(battle.getEnemyIntent().getBuffType() == BuffTypeEnum::DAZE,
                "the roar applies daze");

        // 第二拍：踩踏 15。
        battle.endTurn();  // 咆哮执行
        require(battle.getPlayer().hasBuff(BuffTypeEnum::DAZE),
                "the roar lands daze on the player");
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK,
                "the beat after the roar is a stomp");
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before - 18 - 15,
                "stomp hits for 15");

        // 昏眩只压一个回合：踩踏这一轮过完就该掉了。
        require(!battle.getPlayer().hasBuff(BuffTypeEnum::DAZE),
                "daze only lasts one turn");

        // 第三拍：碾碎 17 伤害 + 3 力量（力量是这一下之后才涨的）。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK_AND_BUFF,
                "the third beat is a crush");
        battle.endTurn();
        require(battle.getPlayer().getHealth() == before - 18 - 15 - 17,
                "crush hits for 17 before the strength arrives");
        require(beast.getBuffStacks(BuffTypeEnum::STRENGTH) == 3,
                "crush adds 3 strength");
    }

    // 寄生进程：感染 ↔ 甩动 交替，死后召唤蠕虫进程顶替站位。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::PARASITE_PROCESS, deck, fullHealth, 23};
        Enemy& parasite = battle.getEnemyAt(0);

        // 额度掷点在 61-64 之间。
        require(parasite.getMaxHealth() >= 61 && parasite.getMaxHealth() <= 64,
                "the parasite rolls 61-64 hp");

        // 第 1 回合：感染，往弃牌堆塞 3 张。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ADD_CARD,
                "turn 1 shuffles infections");

        // 第 2 回合：甩动 4×4。
        battle.endTurn();
        // 多段攻击没有独立种类：它就是 ATTACK，段数记在 hits 上。
        // 4×4 和 16 的区别正是这个段数，所以两条都要断言。
        require(battle.getEnemyIntent().getKind() ==
                    Intent::IntentTypeEnum::ATTACK,
                "turn 2 is a fling");
        require(battle.getEnemyIntent().getHits() == 4,
                "a fling is four separate hits");

        // 结算前先数一下手里有几张「感染」：上一回合塞进弃牌堆的那 3 张
        // 已经洗回来了，它们回合结束各掉 3 点，会和甩动的伤害混在一起。
        // 不把这份代价单独算进去，断言就会写死成一个错的数字。
        int infectionsInHand = 0;
        for (const CardIdEnum card : battle.getHand()) {
            if (card == CardIdEnum::INFECTION) {
                ++infectionsInHand;
            }
        }
        const int before = battle.getPlayer().getHealth();
        battle.endTurn();
        require(battle.getPlayer().getHealth() ==
                    before - 16 - 3 * infectionsInHand,
                "a fling hits 4 times for 4");

        // 打死它：蠕虫爬出来顶替它的站位，战斗不算结束。
        // 先压到 3 点，再打一张 6 点的牌收掉——走真正的出牌路径，
        // 这样才会经过 tryPlayCard 里的亡语结算。
        parasite.loseHealth(parasite.getHealth() - 3);
        require(parasite.isAlive(), "still standing at 3 hp");

        const int generationBefore = battle.getEnemyGeneration();

        // 手牌里混着「感染」（不可打出），不能直接打 0 号位。
        // 先找一张能打的「审慎反击」——它 1 费 6 点，正好收掉剩 3 点的残血。
        int strikeIndex = -1;
        for (int i = 0; i < static_cast<int>(battle.getHand().size()); ++i) {
            if (battle.getHand()[i] == CardIdEnum::CLAUDE_STRIKE) {
                strikeIndex = i;
                break;
            }
        }
        require(strikeIndex >= 0, "a strike is in hand");
        require(battle.tryPlayCard(strikeIndex, 0),
                "the finishing card is played");
        require(!parasite.isAlive(), "the parasite dies");

        // 尸体退场、召唤物顶替：数量不变，所以只能靠版本号发现换人了。
        require(battle.getEnemyCount() == 1,
                "the corpse is replaced, not stacked");
        require(!battle.isOver(),
                "killing the parasite does not end the fight");
        require(battle.getEnemyGeneration() != generationBefore,
                "replacing the corpse bumps the generation");

        Enemy& wriggler = battle.getEnemyAt(0);
        require(wriggler.getId() == RoleIdEnum::WRIGGLER_PROCESS,
                "the wriggler takes the corpse's slot");
        require(wriggler.getCurrentIntent().getKind() ==
                    Intent::IntentTypeEnum::STUN,
                "the wriggler enters stunned");

        // 亡语只触发一次：尸体还躺在 storage 里，但不会再召唤。
        battle.endTurn();
        require(battle.getEnemyCount() == 1,
                "the corpse does not summon again");

        // 打掉蠕虫才算赢。
        wriggler.loseHealth(wriggler.getHealth());
        require(battle.isOver(), "the fight ends when the wriggler dies");
    }

    // 昏眩：一回合只能打出 1 张牌。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(10, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 31};

        // 直接挂上昏眩，模拟「上一回合被野兽咆哮」。
        //
        // fresh 传 false：真实流程里那层是敌方阶段加的、当轮末已经被
        // fresh 保护过一轮了，到玩家回合开始时它就是个普通的旧 buff。
        // 这里传 true 会让它多活一轮，断言「一回合后消失」就会挂。
        battle.getPlayer().addBuff(BuffTypeEnum::DAZE, 1);

        require(battle.canPlayMoreCards(), "one card is still allowed");
        require(battle.tryPlayCard(0, 0), "the first card goes through");
        require(!battle.canPlayMoreCards(), "the second card is locked");

        // 算力还剩 2 点，足够再打一张 1 费的牌，
        // 所以打不出去只可能是昏眩拦的，不是没能量。
        require(battle.getPlayer().getEnergy() > 0,
                "the lock is not an energy problem");
        require(!battle.tryPlayCard(0, 0),
                "the lock is enforced, not just visual");

        // 回合结束后自然掉光。
        battle.endTurn();
        require(!battle.getPlayer().hasBuff(BuffTypeEnum::DAZE),
                "daze wears off after one turn");
        require(battle.canPlayMoreCards(), "the limit is lifted");
    }

    // 人工制品能挡掉昏眩：它是 debuff，和易伤、虚弱一样。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_STRIKE);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 37};
        battle.getPlayer().addBuff(BuffTypeEnum::ARTIFACT, 1, nullptr, true);
        battle.getPlayer().addBuff(BuffTypeEnum::DAZE, 1, nullptr, true);
        require(!battle.getPlayer().hasBuff(BuffTypeEnum::DAZE),
                "artifact blocks daze");
        require(battle.canPlayMoreCards(), "a blocked daze does not limit");
    }

    // ================= 卡牌：多段 / 群体 / 随机 / 失去生命 / 能量 / 回复 =================
    //
    // 第二批 Claude 牌引入了 6 个新结算机制。这里只验机制，不逐张验数值：
    // 以后调平衡改了数字不该让测试挂，机制坏了才该挂。

    // 多段：双重质询 5 伤害 ×2。两段各自结算，所以总共 10 点。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_TWIN_STRIKE);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 41};
        Enemy& foe = battle.getEnemyAt(0);
        const int before = foe.getHealth();
        require(battle.tryPlayCard(0, 0), "twin strike is playable");
        require(foe.getHealth() == before - 10, "twin strike lands both hits");
    }

    // 群体：公开质询 4 伤害 + 1 易伤，两只怪都要吃到。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_THUNDERCLAP);
        Battle battle{EncounterIdEnum::PAIR_OF_NIBBITS, deck, fullHealth, 43};
        const int first = battle.getEnemyAt(0).getHealth();
        const int second = battle.getEnemyAt(1).getHealth();
        require(battle.tryPlayCard(0, 0), "thunderclap is playable");
        require(battle.getEnemyAt(0).getHealth() == first - 4,
                "the primary takes the hit");
        require(battle.getEnemyAt(1).getHealth() == second - 4,
                "the off-target takes it too");
        require(battle.getEnemyAt(1).hasBuff(BuffTypeEnum::VULNERABLE),
                "vulnerable lands on every enemy");
    }

    // 随机：交叉质询 3 伤害 ×3，每段单独重摇，总共 9 点散在两只身上。
    // 两只小啃兽血量一样，所以只能断言总和——正好能验证「三段都打出去了」。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_BOOMERANG);
        Battle battle{EncounterIdEnum::PAIR_OF_NIBBITS, deck, fullHealth, 47};
        const int total = battle.getEnemyAt(0).getHealth() +
                          battle.getEnemyAt(1).getHealth();
        require(battle.tryPlayCard(0, 0), "boomerang is playable");
        require(battle.getEnemyAt(0).getHealth() +
                    battle.getEnemyAt(1).getHealth() ==
                total - 9,
                "three random hits add up to nine");
    }

    // 失去生命：血书先掉自己 2 点额度，再打 15。
    // 这两点走 loseHealth，不是伤害，所以和缓存、易伤都无关。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_HEMOKINESIS);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 53};
        Enemy& foe = battle.getEnemyAt(0);
        const int hp = battle.getPlayer().getHealth();
        const int before = foe.getHealth();
        require(battle.tryPlayCard(0, 0), "hemokinesis is playable");
        require(battle.getPlayer().getHealth() == hp - 2, "it costs 2 health");
        require(foe.getHealth() == before - 15, "and deals 15");
    }

    // 能量：预支算力 0 费，失去 3 额度换 2 点算力。
    // 净赚 2 费——这正是「gainEnergy 不设上限」的意义。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(5, CardIdEnum::CLAUDE_BLOODLETTING);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 59};
        const int energy = battle.getPlayer().getEnergy();
        require(battle.tryPlayCard(0, 0), "bloodletting is playable");
        require(battle.getPlayer().getEnergy() == energy + 2,
                "it grants 2 energy");
    }

    // 回复：尚可挽回回 10 点，并且封顶到最大额度。
    // 满血时先挨一口，否则 heal 无处可回，测不出东西。
    {
        const int fullHealth = createRole(RoleIdEnum::CLAUDE)->getMaxHealth();
        const std::vector<CardIdEnum> deck(10, CardIdEnum::CLAUDE_NOT_YET);
        Battle battle{EncounterIdEnum::LONE_NIBBIT, deck, fullHealth, 61};
        battle.endTurn();  // 让啃咬虫咬一口
        const int hurt = battle.getPlayer().getHealth();
        require(hurt < fullHealth, "the nibbler draws blood");
        require(battle.tryPlayCard(0, 0), "not yet is playable");
        const int expected = hurt + 10 > fullHealth ? fullHealth : hurt + 10;
        require(battle.getPlayer().getHealth() == expected,
                "it heals 10, capped at max");
    }
}
