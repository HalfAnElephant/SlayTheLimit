// Classes/core/Enemy.cpp
#include "core/Enemy.h"

#include <string>
#include <utility>

// ---------- Intent ----------

Intent::Intent(IntentTypeEnum kind, int value, int slot)
    : kind(kind), value(value), slot(slot) {}

Intent Intent::attack(int damage) {
    return Intent(IntentTypeEnum::ATTACK, damage, 0);
}

Intent Intent::defend(int block, int slot) {
    return Intent(IntentTypeEnum::DEFEND, block, slot);
}

std::string Intent::describe() const {
    switch (kind) {
        case IntentTypeEnum::ATTACK:
            return "攻击 " + std::to_string(value) + " 点";
        case IntentTypeEnum::DEFEND:
            return "为 " + std::to_string(slot) + " 号位获得格挡 " +
                   std::to_string(value) + " 点";
        case IntentTypeEnum::NONE:
            break;
    }
    return "未决定";
}

// self 目前用不到，保留参数是为了后续「强化自身」类意图。
void Intent::execute(Enemy&, BattleField& field) const {
    switch (kind) {
        case IntentTypeEnum::ATTACK: {
            // 不选目标，对全体存活玩家生效。
            for (BasePlayerRole* player : field.players) {
                if (player == nullptr || !player->isAlive()) continue;
                player->takeDamage(value);
            }
            return;
        }

        case IntentTypeEnum::DEFEND: {
            // 按站位找目标；该位置没有单位、或单位已阵亡，本次意图作废。
            if (slot < 0) return;
            if (slot >= static_cast<int>(field.enemies.size())) return;
            Enemy* target = field.enemies[slot];
            if (target == nullptr || !target->isAlive()) return;
            target->addBlock(value);
            return;
        }

        case IntentTypeEnum::NONE:
            break;
    }
}

// ---------- Enemy ----------

Enemy::Enemy(RoleIdEnum id, std::string name, int maxHealth)
    : BaseRole(id, std::move(name), maxHealth) {}

void Enemy::takeTurn(BattleField& field) {
    if (!isAlive()) return;  // 出手前已经倒下就跳过

    intent.execute(*this, field);
    intent = Intent{};  // 本回合意图已消耗，清空
}
