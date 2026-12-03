#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string_view>

#include "core/battle/Battle.h"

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
    const auto effect = battle.getCardEffect(0);
    const int enemyHealth = battle.getEnemy().getHealth();
    require(battle.getEnemyIntent().getKind() == Intent::IntentTypeEnum::ATTACK &&
            battle.getEnemyIntent().getValue() == 12, "bit nibbler attack preview");
    require(battle.tryPlayCard(0), "play a card");
    require(battle.getPlayer().getEnergy() == 2, "card energy cost");
    if (effect == CardEffectEnum::DAMAGE) {
        require(battle.getEnemy().getHealth() == enemyHealth - 6, "card damage");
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
            if (victory.getCardEffect(index) != CardEffectEnum::DAMAGE || !victory.tryPlayCard(index)) {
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
}
