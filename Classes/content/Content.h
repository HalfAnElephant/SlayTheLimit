#pragma once

#include <array>

#include "game/Card.h"

enum class CardEffect { Attack, Cache, Unplayable };

/** @brief 定义同类卡牌共享的名称、算力费用、效果及基础和升级数值。 */
class CardConfig {
   public:
    const char* name;
    int cost;
    CardEffect effect;
    int amount;
    int upgradedAmount;

    int getAmount(const Card& card) const {
        return card.isUpgraded() ? upgradedAmount : amount;
    }
};

/** @brief 描述敌方一次行动的伤害以及是否向玩家弃牌堆加入请求噪声。 */
class EnemyAction {
   public:
    int damage;
    bool addsNoise;
};

/** @brief 定义一场遭遇中的敌方名称、初始额度和行动表。 */
class EncounterConfig {
   public:
    const char* name;
    int quota;
    std::array<EnemyAction, 2> actions;
};

/** @brief 定义路线中一个战斗节点的显示名称、胜利 Credits 和候选奖励牌。 */
class BattleNode {
   public:
    const char* label;
    int credits;
    std::array<CardID, 3> rewards;
};

const CardConfig& getCardConfig(const Card& card);
const EncounterConfig& getNoiseEncounter();
const std::array<BattleNode, 2>& getTrialRoute();
