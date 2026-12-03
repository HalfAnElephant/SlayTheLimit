// Classes/core/roles/enemies/Enemy.cpp
#include "core/roles/enemies/Enemy.h"

#include <string>
#include <utility>

// ---------- 随机数 ----------

int nextRandom(BattleField& field, int bound) {
    // 没有随机源时不抛异常：测试里搭的最小战场不该因为少接一个指针就崩。
    // 返回 0 让所有「随机」退化成固定选择，行为仍然可预测。
    if (bound <= 1 || field.randomEngine == nullptr) {
        return 0;
    }
    std::uniform_int_distribution<int> dist(0, bound - 1);
    return dist(*field.randomEngine);
}

// ---------- Intent ----------

Intent::Intent(IntentTypeEnum kind, int value, int slot, BuffTypeEnum buffType,
               bool selfTarget, int block)
    : kind(kind),
      value(value),
      slot(slot),
      buffType(buffType),
      selfTarget(selfTarget),
      block(block) {}

Intent Intent::attack(int damage) {
    return Intent(IntentTypeEnum::ATTACK, damage, 0);
}

Intent Intent::attackMulti(int damage, int hits) {
    Intent intent(IntentTypeEnum::ATTACK, damage, 0);
    // 段数至少 1：写错成 0 段会让招式变成什么都不做，不如直接兜住。
    intent.hits = hits > 0 ? hits : 1;
    return intent;
}

Intent Intent::attackAndDebuff(int damage, BuffTypeEnum type, int stacks) {
    Intent intent(IntentTypeEnum::ATTACK_AND_DEBUFF, damage, 0, type);
    intent.statusStacks = stacks;
    return intent;
}

Intent Intent::attackAndBuff(int damage, BuffTypeEnum type, int stacks) {
    // 第四个参数是 buff 种类，第五个参数 true 表示状态加在自己身上。
    Intent intent(IntentTypeEnum::ATTACK_AND_BUFF, damage, 0, type, true);
    intent.statusStacks = stacks;
    return intent;
}

Intent Intent::attackAndBlock(int damage, int selfBlock) {
    // block 是构造函数的最后一个参数，这里显式传进去。
    return Intent(IntentTypeEnum::ATTACK, damage, 0, BuffTypeEnum::VULNERABLE, false,
                  selfBlock);
}

Intent Intent::defend(int block, int slot) {
    return Intent(IntentTypeEnum::DEFEND, block, slot);
}

Intent Intent::buffSelf(BuffTypeEnum type, int stacks) {
    // 最后一个参数 true：作用对象是自己。
    return Intent(IntentTypeEnum::BUFF, stacks, 0, type, true);
}

Intent Intent::debuffPlayers(BuffTypeEnum type, int stacks) {
    // selfTarget 为 false：对全体存活玩家生效，和攻击一致。
    return Intent(IntentTypeEnum::BUFF, stacks, 0, type, false);
}

Intent Intent::addCards(CardIdEnum card, int count) {
    Intent intent(IntentTypeEnum::ADD_CARD, count, 0);
    intent.card = card;
    return intent;
}

std::string Intent::describe() const {
    switch (kind) {
        case IntentTypeEnum::ATTACK:
            // 带格挡的招式（如「犹豫斩击」）要把两件事都说清楚，
            // 玩家才能一眼看出这回合是纯输出还是边打边架。
            if (block > 0) {
                return "攻击 " + std::to_string(value) + " 点并格挡 " +
                       std::to_string(block) + " 点";
            }
            // 多段招式写成「3×2」而不是「6」，玩家才知道格挡要分开吃。
            if (hits > 1) {
                return "攻击 " + std::to_string(value) + "×" +
                       std::to_string(hits) + " 点";
            }
            return "攻击 " + std::to_string(value) + " 点";
        case IntentTypeEnum::ATTACK_AND_DEBUFF:
            return "攻击 " + std::to_string(value) + " 点并给全体玩家上 " +
                   getBuffInfo(buffType).name + " " + std::to_string(statusStacks) +
                   " 层";
        case IntentTypeEnum::ATTACK_AND_BUFF:
            return "攻击 " + std::to_string(value) + " 点并给自己上 " +
                   getBuffInfo(buffType).name + " " + std::to_string(statusStacks) +
                   " 层";
        case IntentTypeEnum::DEFEND:
            return "给 " + std::to_string(slot) + " 号位增加格挡 " +
                   std::to_string(value) + " 点";
        case IntentTypeEnum::BUFF: {
            // 上状态只有两种目标：自己，或者全体玩家。
            const std::string target = selfTarget ? "自己" : "全体玩家";
            return "给" + target + "上" + getBuffInfo(buffType).name + " " +
                   std::to_string(value) + " 层";
        }
        case IntentTypeEnum::ADD_CARD:
            return "洗入 " + std::to_string(value) + " 张" + getCard(card).name;
        case IntentTypeEnum::NONE:
            break;
    }
    return "未决定";
}

// self 是出手的敌人，用来应用攻方修正（力量、虚弱）。
void Intent::execute(Enemy& self, BattleField& field) const {
    switch (kind) {
        case IntentTypeEnum::ATTACK: {
            // 多段：每一段都对全体存活玩家单独结算一次。
            // 不能把「2×3」直接算成「一次 6 点」——每段都要各自过一遍
            // 格挡和易伤，拆开结算才会和原版一致。
            for (int hit = 0; hit < hits; ++hit) {
                for (BasePlayerRole* player : field.players) {
                    if (player == nullptr || !player->isAlive()) continue;
                    // 走 dealDamage 而不是 player->takeDamage：
                    // 这样敌人身上的力量/虚弱、玩家身上的易伤/格挡都会自动结算。
                    self.dealDamage(*player, value);
                    if (!self.isAlive()) return;
                }
            }
            // 打完再架住。放在伤害之后，是因为「先打再格挡」和「先格挡再打」
            // 对结果没有影响（格挡只影响之后的伤害），这里按招式描述的顺序写。
            if (block > 0) {
                self.addBlock(block);
            }
            return;
        }

        case IntentTypeEnum::ATTACK_AND_DEBUFF: {
            // 先打伤害，再上状态。顺序和原版一致：
            // 这一下不会吃到本次才上的脆弱/易伤。
            for (int hit = 0; hit < hits; ++hit) {
                for (BasePlayerRole* player : field.players) {
                    if (player == nullptr || !player->isAlive()) continue;
                    self.dealDamage(*player, value);
                    if (!self.isAlive()) return;
                }
            }
            for (BasePlayerRole* player : field.players) {
                if (player == nullptr || !player->isAlive()) continue;
                player->addBuff(buffType, statusStacks, &self, true);
            }
            return;
        }

        case IntentTypeEnum::ATTACK_AND_BUFF: {
            // 先打伤害，再给自己上状态。顺序和 ATTACK_AND_DEBUFF 一致：
            // 这一下不吃本次才涨的力量。
            for (int hit = 0; hit < hits; ++hit) {
                for (BasePlayerRole* player : field.players) {
                    if (player == nullptr || !player->isAlive()) continue;
                    self.dealDamage(*player, value);
                    // 被荆棘反死就直接结束，死了还涨力量没有意义。
                    if (!self.isAlive()) return;
                }
            }
            self.addBuff(buffType, statusStacks);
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

        case IntentTypeEnum::BUFF: {
            // 强化自己（力量、荆棘这类）。
            if (selfTarget) {
                self.addBuff(buffType, value);
                return;
            }
            // 否则对全体存活玩家生效，和攻击一样不区分站位。
            for (BasePlayerRole* player : field.players) {
                if (player == nullptr || !player->isAlive()) continue;
                // 第三个参数是施加者：缩小这类「直到施加者死亡」的 buff
                // 靠它判断失效。易伤、虚弱这些不绑定来源的 buff 会忽略它。
                // 玩家减层排在敌人行动之后，这次新增的层数到下一轮再减。
                player->addBuff(buffType, value, &self, true);
            }
            return;
        }

        case IntentTypeEnum::ADD_CARD: {
            // 没接弃牌堆就什么都不做，避免空指针。
            if (field.discardPile == nullptr || value <= 0) return;
            for (int i = 0; i < value; ++i) {
                field.discardPile->push_back(card);
            }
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

    // 回合结束类的被动（领地意识）。
    // 荆棘反伤有可能在上一句里把它打死，死了就不再成长。
    if (isAlive()) {
        tickBuffs(BuffTimingEnum::TURN_END);
    }

    intent = Intent{};  // 本回合意图已消耗，清空
}
