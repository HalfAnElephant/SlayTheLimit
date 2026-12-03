#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "core/battle/Battle.h"
#include "core/roles/enemies/noise_overgrowth/KinFollowerRole.h"
#include "core/roles/enemies/noise_overgrowth/KinPriestRole.h"
#include "core/route/EncounterDirector.h"

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(message.data());
    }
}

int main() {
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

    auto anotherRole = createRole(RoleIdEnum::GPT);
    auto enemy = createRole(RoleIdEnum::REQUEST_NOISE_SWARM);
    BattleField field{{player, anotherRole->asPlayer()}, {enemy->asEnemy()}};
    auto& swarm = *enemy->asEnemy();
    swarm.rollIntent(field, 0);
    swarm.takeTurn(field);
    require(player->getHealth() == health - 6 && anotherRole->getHealth() == 69,
            "attack reaches all living players");
    require(swarm.getCurrentIntent().isNone(), "executed intent clears");
    Intent::defend(6, 1).execute(swarm, field);
    require(enemy->getBlock() == 0, "missing defense target receives no fallback block");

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

    std::mt19937 random{42};
    field.randomEngine = &random;
    swarm.rollIntent(field, 1);
    require(swarm.getCurrentIntent().getValue() == 2 &&
            swarm.getCurrentIntent().getHits() == 3, "middle swarm opens with 2 x 3");
    const std::mt19937 untouched{42};
    require(random == untouched, "opening whirlwind does not roll RNG");

    enemy->loseHealth(enemy->getHealth() - 1);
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
    require(getStrongPool().size() == 11, "strong pool is missing only Fogmog");
    require(getBossPool().size() == 2, "boss pool is missing only the Beast");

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
}
