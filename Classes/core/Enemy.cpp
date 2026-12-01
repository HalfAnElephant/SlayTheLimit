// Classes/core/Enemy.cpp
#include "core/Role.h"

#include <string>
#include <utility>

// ---------- Intent ----------

Intent::Intent(Kind kind, int value, int slot)
    : kind_(kind), value_(value), slot_(slot) {}

Intent Intent::Attack(int damage) { return Intent(Kind::kAttack, damage, 0); }

Intent Intent::Defend(int block, int slot) {
    return Intent(Kind::kDefend, block, slot);
}

std::string Intent::Describe() const {
    switch (kind_) {
        case Kind::kAttack:
            return "攻击 " + std::to_string(value_) + " 点";
        case Kind::kDefend:
            return "为 " + std::to_string(slot_) + " 号位获得格挡 " +
                   std::to_string(value_) + " 点";
        case Kind::kNone:
            break;
    }
    return "未决定";
}

// self 目前用不到，保留参数是为了后续「强化自身」类意图。
void Intent::Execute(Enemy&, BattleField& field) const {
    switch (kind_) {
        case Kind::kAttack: {
            // 不选目标，对全体存活玩家生效。
            for (PlayerRole* player : field.players) {
                if (player == nullptr || !player->IsAlive()) continue;
                player->TakeDamage(value_);
            }
            return;
        }

        case Kind::kDefend: {
            // 按站位找目标；该位置没有单位、或单位已阵亡，本次意图作废。
            if (slot_ < 0) return;
            if (slot_ >= static_cast<int>(field.enemies.size())) return;
            Enemy* target = field.enemies[slot_];
            if (target == nullptr || !target->IsAlive()) return;
            target->AddBlock(value_);
            return;
        }

        case Kind::kNone:
            break;
    }
}

// ---------- Enemy ----------

Enemy::Enemy(RoleId id, std::string name, int max_hp)
    : Role(id, std::move(name), max_hp) {}

void Enemy::TakeTurn(BattleField& field) {
    if (!IsAlive()) return;  // 出手前已经倒下就跳过

    intent_.Execute(*this, field);
    intent_ = Intent{};  // 本回合意图已消耗，清空
}
