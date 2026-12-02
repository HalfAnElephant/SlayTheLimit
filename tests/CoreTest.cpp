#include <cstddef>
#include <stdexcept>
#include <string_view>

#include "core/battle/Battle.h"

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(message.data());
    }
}

int main() {
    for (const int id : {0, 1, 2, 100, 101}) {
        const auto roleId = static_cast<RoleIdEnum>(id);
        const auto role = createRole(roleId);
        require(role->getId() == roleId, "factory returned the wrong role");
        require((role->asPlayer() != nullptr) == (id < 100), "wrong player conversion");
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
    require(battle.getEnemyIntent().getKind() == Intent::IntentTypeEnum::ATTACK &&
            battle.getEnemyIntent().getValue() == 5, "noise swarm attack preview");
    require(battle.tryPlayCard(0), "play a card");
    require(battle.getPlayer().getEnergy() == 2, "card energy cost");
    if (effect == CardEffectEnum::DAMAGE) {
        require(battle.getEnemy().getHealth() == 24, "card damage");
    } else {
        require(battle.getPlayer().getBlock() == 5, "card block");
    }
    battle.endTurn();
    require(battle.getPlayer().getHealth() == (effect == CardEffectEnum::DAMAGE ? 67 : 72),
            "enemy attack respects player block");
    require(battle.getHand().size() == Battle::CARDS_PER_TURN, "discard, reshuffle and draw");
    require(battle.getPlayer().getEnergy() == 3, "next turn energy");
    for (int turn = 0; turn < 16 && !battle.isOver(); ++turn) {
        battle.endTurn();
    }
    require(battle.isOver() && !battle.getPlayer().isAlive(), "battle defeat");
    require(!battle.tryPlayCard(0), "cannot play after battle");

    Battle victory(RoleIdEnum::NOISE_SWARM, {CardIdEnum::TOKEN_THROW}, 72);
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

    Battle leech(RoleIdEnum::TOKEN_LEECH, {CardIdEnum::TOKEN_THROW}, 72);
    require(leech.getEnemyIntent().getValue() == 7, "first turn attack preview");
    leech.endTurn();
    leech.endTurn();
    require(leech.getPlayer().getHealth() == 58, "two 7-point attacks");
    require(leech.getEnemyIntent().getKind() == Intent::IntentTypeEnum::DEFEND &&
            leech.getEnemyIntent().getSlot() == 0, "turn three block preview");
    leech.endTurn();
    require(leech.getPlayer().getHealth() == 58 &&
            leech.getEnemy().getBlock() == 6, "turn three block resolves");
    require(leech.tryPlayCard(0) && leech.getEnemy().getHealth() == 50 &&
            leech.getEnemy().getBlock() == 0, "enemy block absorbs card damage");
    leech.endTurn();
    require(leech.getPlayer().getHealth() == 51, "turn four resumes attacking");

    auto anotherRole = createRole(RoleIdEnum::GPT);
    auto enemy = createRole(RoleIdEnum::NOISE_SWARM);
    BattleField field{{player, anotherRole->asPlayer()}, {enemy->asEnemy()}};
    enemy->asEnemy()->rollIntent(field.turn);
    enemy->asEnemy()->takeTurn(field);
    require(player->getHealth() == health - 8 && anotherRole->getHealth() == 67,
            "attack reaches all living players");
    require(enemy->asEnemy()->getCurrentIntent().isNone(), "executed intent clears");
    Intent::defend(6, 1).execute(*enemy->asEnemy(), field);
    require(enemy->getBlock() == 0, "missing defense target receives no fallback block");
}
