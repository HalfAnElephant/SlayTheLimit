// Classes/core/battle/BattleField.cpp
#include "core/battle/BattleField.h"

#include <stdexcept>

#include "core/roles/enemies/Enemy.h"

BattleField::BattleField(BasePlayerRole& player, std::mt19937& random,
                         std::vector<CardIdEnum>& discardPile)
    : player(&player), random(&random), discard(&discardPile) {
    // 正式流程是单人；多玩家由 addPlayer 追加。
    players.push_back(&player);
}

Enemy& BattleField::addEnemy(MonsterIdEnum monster, int position) {
    return addEnemy(toRoleId(monster), position);
}

Enemy& BattleField::addEnemy(RoleIdEnum id, int position) {
    // 稠密站位的唯一守门人：只允许紧接在末尾。
    // 写错编队时在这里立刻炸掉，比留一个会指错怪的战场好。
    if (position != getEnemyCount()) {
        throw std::invalid_argument(
            "enemy position must be the next free slot");
    }

    // 血量掷点走本场战斗的随机源，同一 seed 的编队和血量都可复现。
    auto role = createRole(id, *random);
    if (!role || role->asEnemy() == nullptr) {
        throw std::invalid_argument("role is not an enemy");
    }

    Enemy* foe = role->asEnemy();
    storage.push_back(std::move(role));
    byPosition.push_back(foe);
    return *foe;
}

Enemy& BattleField::summon(MonsterIdEnum monster) {
    // 位置由战场自己算：追加到末尾，永远稠密。
    return addEnemy(monster, getEnemyCount());
}

Enemy& BattleField::getEnemyAt(int index) {
    return *byPosition.at(static_cast<std::size_t>(index));
}

const Enemy& BattleField::getEnemyAt(int index) const {
    return *byPosition.at(static_cast<std::size_t>(index));
}

bool BattleField::isCleared() const {
    for (const Enemy* foe : byPosition) {
        if (foe != nullptr && foe->isAlive() && !foe->isMinion()) {
            return false;
        }
    }
    return true;
}

void BattleField::forEachEnemy(const std::function<void(Enemy&)>& fn) {
    // 用下标而不是 range-for：回调里可能召唤新单位，
    // 那会把 byPosition 撑大并让迭代器失效。每次重新取 byPosition[i] 是安全的。
    const std::size_t count = byPosition.size();
    for (std::size_t i = 0; i < count; ++i) {
        Enemy* foe = byPosition[i];
        if (foe != nullptr) {
            fn(*foe);
        }
    }
}

void BattleField::forEachAliveEnemy(const std::function<void(Enemy&)>& fn) {
    const std::size_t count = byPosition.size();
    for (std::size_t i = 0; i < count; ++i) {
        Enemy* foe = byPosition[i];
        if (foe != nullptr && foe->isAlive()) {
            fn(*foe);
        }
    }
}
