// Classes/core/battle/BattleField.cpp
// 战场同时管理对象的所有权与行动顺序。召唤可能导致指针数组重新分配，原对象地址与数组迭代器的有效期要分别判断。
#include "core/battle/BattleField.h"

#include <stdexcept>

#include "core/roles/enemies/Enemy.h"

BattleField::BattleField(BasePlayerRole& player, std::mt19937& random,
                         std::vector<CardIdEnum>& discardPile)
    : player(&player), random(&random), discard(&discardPile) {
    players.push_back(&player);
    cardCounts.emplace_back();  // 计数表和 players 同下标一一对应
}

void BattleField::discardStatus(CardIdEnum id, int count) {
    if (count <= 0) return;
    if (discard) discard->insert(discard->end(), count, id);
    if (partnerPiles) partnerPiles->discardStatus(id, count);
}

void BattleField::disruptDraw(int operation, int count) {
    if (partnerPiles) partnerPiles->disruptDraw(operation, count);
    if (!draw || !discard || count <= 0) return;
    if (operation == 5) {
        draw->insert(draw->end(), count, CardIdEnum::WOUND);
        return;
    }
    auto& destination = operation == 2 && sealed ? *sealed : *discard;
    while (count-- > 0 && !draw->empty()) {
        destination.push_back(draw->back());
        draw->pop_back();
    }
    if (operation == 2) sealedUntil = turn + 2;
}

int BattleField::indexOfPlayer(const BasePlayerRole& who) const {
    for (std::size_t i = 0; i < players.size(); ++i) {
        if (players[i] == &who) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void BattleField::recordCardPlayed(BasePlayerRole& who, CardIdEnum card) {
    const int index = indexOfPlayer(who);
    if (index < 0) {
        throw std::invalid_argument("player is not on this field");
    }
    lastCard = card;
    hasLastCard = true;
    ++cardCounts[index].thisTurn;
    ++cardCounts[index].total;

    // 顺手通知全体敌人：有些特性要看「玩家这一回合打了几张」。
    // 放在这里而不是让怪物自己去数，是因为出牌只有这一个入口，
    // 广播一次就不会漏；怪物也不必持有战场引用来反向查询。
    // 只通知存活单位——尸体不再吃任何状态。
    for (Enemy* foe : byPosition) {
        if (foe != nullptr && foe->isAlive()) {
            foe->onCardPlayed(card, who);
        }
    }
}

int BattleField::getCardsPlayedThisTurn(const BasePlayerRole& who) const {
    // 查不到就当 0：这个接口会被 UI 和敌人招式频繁调用，
    // 不该因为一个不在场上的引用把整场战斗炸掉。
    const int index = indexOfPlayer(who);
    return index < 0 ? 0 : cardCounts[index].thisTurn;
}

int BattleField::getCardsPlayedTotal(const BasePlayerRole& who) const {
    const int index = indexOfPlayer(who);
    return index < 0 ? 0 : cardCounts[index].total;
}

void BattleField::resetTurnCardCounts() {
    for (PlayerCardCount& count : cardCounts) {
        count.thisTurn = 0;
    }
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
    ++generation;  // 阵容变了，视图要重建立绘
    return *foe;
}

int BattleField::liveAssistants() const {
    int count=0;
    for (const Enemy* enemy:byPosition)
        if (enemy->getId()==RoleIdEnum::MINI_AGENT && enemy->isAlive()) ++count;
    return count;
}

Enemy& BattleField::summon(MonsterIdEnum monster) {
    // 重用已退场代理的站位，不让长期战斗积累无限多具尸体。
    if (monster==MonsterIdEnum::MINI_AGENT) {
        for (auto* enemy:byPosition) {
            if (enemy->getId()!=RoleIdEnum::MINI_AGENT || enemy->isAlive()) continue;
            enemy->revive();
            enemy->deathResolved=false;
            ++generation;
            return *enemy;
        }
    }
    // 位置由战场自己算：追加到末尾，永远稠密。
    return addEnemy(monster, getEnemyCount());
}

void BattleField::resolveDeaths() {
    // 用快照长度：顶替站位不改变长度，但保持和 endTurn 里 actingCount
    // 一致的写法，万一以后改成「追加」也不会被扩容打断。
    const std::size_t count = byPosition.size();
    for (std::size_t i = 0; i < count; ++i) {
        Enemy* corpse = byPosition[i];
        if (corpse == nullptr || corpse->isAlive()) {
            continue;
        }

        if (!corpse->deathResolved) {
            corpse->deathResolved = true;
            corpse->onDeath(*this);
        }
        // 取走亡语。取过就清空，所以这具尸体下一轮再被扫到也不会重复召唤。
        const std::optional<MonsterIdEnum> monster = corpse->takeDeathSummon();
        if (!monster) {
            // 没有亡语：尸体留在战场上，由视图显示「已倒下」。
            continue;
        }

        auto role = createRole(toRoleId(*monster), *random);
        Enemy* born = role != nullptr ? role->asEnemy() : nullptr;
        if (born == nullptr) {
            // 编号没接工厂（还没实现的怪）：保持原状，别把尸体也一起弄丢。
            continue;
        }

        // 尸体退场，召唤物顶替它的站位。
        //
        // 尸体对象不销毁，只是从 byPosition 里摘掉：敌人的 buff 可能用裸指针
        // 记着施加者，销毁会让那些指针悬空。所有权仍留在 storage，
        // 随战场一起析构。
        storage.push_back(std::move(role));
        byPosition[i] = born;

        // 数量没变，但场上换人了，视图必须重建立绘。
        ++generation;
    }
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
