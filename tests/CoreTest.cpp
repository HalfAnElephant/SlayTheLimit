#include <cstddef>
#include <stdexcept>
#include <string_view>

#if __has_include("core/BaseRole.h")
#include "core/BaseRole.h"
using TestRoleId = RoleIdEnum;
#else
#include "core/Role.h"
// shortcut: 两套角色 API 的拼写共存，合并 PR #11 后移除旧拼写映射。
using TestRoleId = RoleId;
#define createRole CreateRole
#define getId Id
#define asPlayer AsPlayer
#define getHealth Hp
#define getBlock Block
#define getEnergy Energy
#define spendEnergy SpendEnergy
#define resetEnergy ResetEnergy
#define takeDamage TakeDamage
#define addBlock AddBlock
#endif

#if __has_include("core/Battle.h")
#include "core/Battle.h"
#endif

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(message.data());
    }
}

int main() {
    for (const int id : {0, 1, 2, 100, 101}) {
        const auto roleId = static_cast<TestRoleId>(id);
        const auto role = createRole(roleId);
        require(role->getId() == roleId, "factory returned the wrong role");
        require((role->asPlayer() != nullptr) == (id < 100), "wrong player conversion");
    }

    auto role = createRole(static_cast<TestRoleId>(0));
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

#if __has_include("core/Battle.h")
    Battle battle;
    require(battle.getHand().size() == Battle::CARDS_PER_TURN, "initial draw");
    require(!battle.tryPlayCard(battle.getHand().size()), "invalid hand index");
    const auto effect = battle.getCardEffect(0);
    require(battle.tryPlayCard(0), "play a card");
    require(battle.getPlayer().getEnergy() == 2, "card energy cost");
    if (effect == CardEffectEnum::DAMAGE) {
        require(battle.getEnemy().getHealth() == 24, "card damage");
    } else {
        require(battle.getPlayer().getBlock() == 5, "card block");
    }
    battle.endTurn();
    require(battle.getHand().size() == Battle::CARDS_PER_TURN, "discard, reshuffle and draw");
    require(battle.getPlayer().getEnergy() == 3, "next turn energy");
    for (int turn = 0; turn < 12 && !battle.isOver(); ++turn) {
        battle.endTurn();
    }
    require(battle.isOver() && !battle.getPlayer().isAlive(), "battle defeat");
    require(!battle.tryPlayCard(0), "cannot play after battle");

    Battle victory;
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
#endif
}
