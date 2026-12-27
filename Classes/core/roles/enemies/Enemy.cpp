// Classes/core/roles/enemies/Enemy.cpp
// 从意图工厂到 describe 和 execute 可以追踪一招的完整过程。描述与执行读取同一份参数，刷新提示时无需重新消耗随机数。
#include "core/roles/enemies/Enemy.h"

#include <string>
#include <utility>

// ---------- 随机数 ----------

int nextRandom(BattleField& field, int bound) {
    // 没有随机源时不抛异常：测试里搭的最小战场不该因为少接一个指针就崩。
    // 返回 0 让所有「随机」退化成固定选择，行为仍然可预测。
    if (bound <= 1 || field.getRandomEngine() == nullptr) {
        return 0;
    }
    std::uniform_int_distribution<int> dist(0, bound - 1);
    return dist(*field.getRandomEngine());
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

Intent Intent::attackAndAddCard(int damage, CardIdEnum card, int count) {
    // value 留给伤害，张数单独记在 cardCount 上。
    Intent intent(IntentTypeEnum::ATTACK_AND_ADD_CARD, damage, 0);
    intent.card = card;
    intent.cardCount = count > 0 ? count : 0;
    return intent;
}

Intent Intent::addCardsAndBuff(CardIdEnum card, int count, BuffTypeEnum type,
                               int stacks) {
    // 这个意图不造成伤害，所以 value 可以放心拿来存张数，和 ADD_CARD 一致。
    Intent intent(IntentTypeEnum::ADD_CARD_AND_BUFF, count, 0, type, true);
    intent.card = card;
    intent.statusStacks = stacks;
    return intent;
}

Intent Intent::summon(MonsterIdEnum monster) {
    // 这个意图不造成伤害也不上状态，value / slot 都不参与结算。
    // 站位由战场自己算（永远追加到末尾），所以这里只记「召唤谁」。
    Intent intent(IntentTypeEnum::SUMMON, 0, 0);
    intent.monster = monster;
    return intent;
}

Intent Intent::pressure(int operation, int amount) {
    return Intent(IntentTypeEnum::PRESSURE, amount, operation);
}

Intent Intent::stun() {
    // 眩晕不带任何数值：它唯一的作用就是让 execute 什么都不做。
    // label 留空，describe 会用默认的「眩晕」。
    return Intent(IntentTypeEnum::STUN, 0, 0);
}

Intent Intent::sleep() {
    // 和眩晕共用执行分支，只换意图栏上的字。
    return skipTurn("沉睡");
}

Intent Intent::skipTurn(const char* label) {
    Intent intent(IntentTypeEnum::STUN, 0, 0);
    intent.label = label;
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
        case IntentTypeEnum::ATTACK_AND_ADD_CARD:
            // 和 ATTACK 一样，多段时写成「6×2」，玩家才知道格挡要分开吃。
            if (hits > 1) {
                return "攻击 " + std::to_string(value) + "×" +
                       std::to_string(hits) + " 点并洗入 " +
                       std::to_string(cardCount) + " 张" + getCard(card).name;
            }
            return "攻击 " + std::to_string(value) + " 点并洗入 " +
                   std::to_string(cardCount) + " 张" + getCard(card).name;
        case IntentTypeEnum::ADD_CARD_AND_BUFF:
            return "洗入 " + std::to_string(value) + " 张" + getCard(card).name +
                   "并给自己上 " + getBuffInfo(buffType).name + " " +
                   std::to_string(statusStacks) + " 层";
        case IntentTypeEnum::SUMMON:
            // 玩家要能从意图条看出「这回合它要叫帮手」，
            // 所以这里把召唤对象的名字写出来。
            return "召唤 " + std::string(getMonsterInfo(monster).name);
        case IntentTypeEnum::PRESSURE:
            switch (slot) {
                case 0: return "下回合扣除 " + std::to_string(value) + " 算力";
                case 1: return "弃置抽牌堆顶 " + std::to_string(value) + " 张牌";
                case 2: return "封存 " + std::to_string(value) + " 张牌一回合";
                case 3: return "复制上一张牌的伤害、缓存和状态";
                case 4: return "立即终止运行（无视缓存与缓冲）";
                case 5: return "抽牌堆污染 " + std::to_string(value) + " 张伤口";
                case 7: return "攻击 " + std::to_string(value) + "，下回合扣除 1 算力";
                default: return "规则压力";
            }
        case IntentTypeEnum::STUN:
            // 把「不行动」写清楚，否则玩家会以为是漏了意图。
            // 顺带和手牌里的「晕眩」区分开：那个是卡，这个是状态。
            // 标签可覆盖：沉睡走的是同一个分支，只是换了个说法。
            return std::string(label != nullptr ? label : "眩晕") +
                   "（本回合不行动）";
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
                for (BasePlayerRole* player : field.getPlayers()) {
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
                for (BasePlayerRole* player : field.getPlayers()) {
                    if (player == nullptr || !player->isAlive()) continue;
                    self.dealDamage(*player, value);
                    if (!self.isAlive()) return;
                }
            }
            for (BasePlayerRole* player : field.getPlayers()) {
                if (player == nullptr || !player->isAlive()) continue;
                player->addBuff(buffType, statusStacks, &self, true);
            }
            return;
        }

        case IntentTypeEnum::ATTACK_AND_BUFF: {
            // 先打伤害，再给自己上状态。顺序和 ATTACK_AND_DEBUFF 一致：
            // 这一下不吃本次才涨的力量。
            for (int hit = 0; hit < hits; ++hit) {
                for (BasePlayerRole* player : field.getPlayers()) {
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
            if (slot >= field.getEnemyCount()) return;
            Enemy* target = &field.getEnemyAt(slot);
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
            for (BasePlayerRole* player : field.getPlayers()) {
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
            if (field.getDiscardPile() == nullptr || value <= 0) return;
            for (int i = 0; i < value; ++i) {
                field.getDiscardPile()->push_back(card);
            }
            return;
        }

        case IntentTypeEnum::ATTACK_AND_ADD_CARD: {
            // 先打伤害，再洗牌。和 ATTACK_AND_DEBUFF 的「先打后上」一致。
            for (int hit = 0; hit < hits; ++hit) {
                for (BasePlayerRole* player : field.getPlayers()) {
                    if (player == nullptr || !player->isAlive()) continue;
                    self.dealDamage(*player, value);
                    // 被荆棘反死就直接结束，死了还塞牌没有意义。
                    if (!self.isAlive()) return;
                }
            }
            // 没接弃牌堆就只结算伤害，避免空指针。
            if (field.getDiscardPile() == nullptr || cardCount <= 0) return;
            for (int i = 0; i < cardCount; ++i) {
                field.getDiscardPile()->push_back(card);
            }
            return;
        }

        case IntentTypeEnum::ADD_CARD_AND_BUFF: {
            // 洗牌和涨力量之间没有先后依赖，按招式描述的语序来。
            if (field.getDiscardPile() != nullptr && value > 0) {
                for (int i = 0; i < value; ++i) {
                    field.getDiscardPile()->push_back(card);
                }
            }
            self.addBuff(buffType, statusStacks);
            return;
        }

        case IntentTypeEnum::SUMMON: {
            // 召唤走战场自己的入口：位置由战场算，调用方不管站位。
            // 战场负责把新单位放进容器，所以这里不需要再回写任何东西。
            field.summon(monster);
            return;
        }

        case IntentTypeEnum::PRESSURE:
            switch (slot) {
                case 0: field.nextEnergyLoss += value; break;
                case 1:
                case 2:
                    if (field.draw && field.getDiscardPile()) {
                        for (int n = 0; n < value && !field.draw->empty(); ++n) {
                            const CardIdEnum id = field.draw->back(); field.draw->pop_back();
                            if (slot == 2 && field.sealed) field.sealed->push_back(id);
                            else field.getDiscardPile()->push_back(id);
                        }
                        if (slot == 2) field.sealedUntil = field.turn + 2;
                    }
                    break;
                case 3:
                    if (field.hasLastCard) {
                        const Card& copied = getCard(field.lastCard);
                        for (int i = 0; i < copied.effectCount && self.isAlive(); ++i) {
                            const auto& e = copied.effects[i];
                            if (e.kind == CardEffectEnum::DAMAGE) {
                                for (int hit = 0; hit < e.hits && self.isAlive(); ++hit) self.dealDamage(field.getPlayer(), e.amount);
                            } else if (e.kind == CardEffectEnum::BLOCK) self.addBlock(e.amount);
                            else if (e.kind == CardEffectEnum::APPLY_BUFF) {
                                if (isDebuffBuff(e.buff)) field.getPlayer().addBuff(e.buff, e.amount, &self, true);
                                else self.addBuff(e.buff, e.amount);
                            } else if (e.kind == CardEffectEnum::SPECIAL && copied.type == CardTypeEnum::ATTACK) {
                                // 回放只取基础攻击，不借用玩家的职业资源。
                                if (baseCard(field.lastCard) != CardIdEnum::GPT_TOOL_BURST)
                                    self.dealDamage(field.getPlayer(), e.amount);
                            }
                        }
                    }
                    break;
                case 4: field.getPlayer().terminate(); break;
                case 5:
                    if (field.draw) for (int n = 0; n < value; ++n) field.draw->push_back(CardIdEnum::WOUND);
                    break;
                case 7: self.dealDamage(field.getPlayer(), value); ++field.nextEnergyLoss; break;
                default: break;
            }
            return;
        case IntentTypeEnum::STUN:
            // 眩晕：什么都不做。
            // 意图不需要手动清除——takeTurn 结算完会统一把 intent 置空，
            // 所以这一层只要「什么都不干」就够，天然只生效一次。
            return;

        case IntentTypeEnum::NONE:
            break;
    }
}

// ---------- Enemy ----------

Enemy::Enemy(RoleIdEnum id, std::string name, int maxHealth)
    : BaseRole(id, std::move(name), maxHealth) {}

void Enemy::revive() {
    // 只处理「确实死着」的情况：活着时调用不该回血。
    if (isAlive()) return;

    // 复活 = 重新构造一只同样的怪：血量回满、格挡清空、状态全清、意图清空。
    //
    // heal 会把额度夹在上限内，所以直接传「上限 - 当前」就是回满。
    // 当前额度是 0（死着），传上限即可，但写成差值更直观。
    heal(getMaxHealth() - getHealth());
    clearBlock();

    // 死前挂着的状态一件都不带走。
    // 尸体在死亡期间不走 tickBuffs / decayBuffs，不清的话这些层数会原样冻住。
    clearBuffs();

    // 上一回合的意图在死亡时已经执行过或被清空，
    // 这里再清一次，保证复活后不会带着一份过期意图进入新回合。
    intent = Intent{};

    // 派生类自己的计数器（连击次数、招式是否用过）也要一起归零。
    onRevive();
}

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

std::optional<MonsterIdEnum> Enemy::takeDeathSummon() {
    // exchange 一步完成「读出旧值」和「写入空」。
    // 分成「先读再清」两句的话，中间一旦抛异常就会留下
    // 「读过但没清」的状态，那只怪会被召唤第二次。
    return std::exchange(deathSummon, std::nullopt);
}
