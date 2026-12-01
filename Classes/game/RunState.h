#pragma once

#include "content/Content.h"
#include "game/roles/Role.h"

enum class BattleOutcome { Ongoing, Victory, Defeat };

/** @brief 保存一局攀塔中跨战斗延续的额度、永久牌组、节点进度和奖励。 */
class RunState {
   private:
    const Role* role;
    int currentQuota;
    std::vector<Card> keepCard;
    std::size_t nodeIndex = 0;
    int credits = 0;
    bool rewardPending = false;

   public:
    explicit RunState(RoleID roleId);
    const Role& getRole() const { return *role; }
    RoleID getRoleId() const;
    int getCurrentQuota() const;
    int getMaxQuota() const;
    const std::vector<Card>& getKeepCard() const;

    int getCredits() const { return credits; }
    std::size_t getNodeIndex() const { return nodeIndex; }
    const BattleNode* getNode() const;
    bool hasReward() const { return rewardPending; }
    bool submitVictory(std::size_t node,
                       BattleOutcome outcome,
                       int remainingQuota);
    bool finishReward(int choice);
};
