// Classes/core/roles/enemies/compute_furnace/ComputePlundererRole.h
// 3011 算力掠夺者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 3011 算力掠夺者（Compute Plunderer）：算力熔炉的精英。
 *
 *  额度 125。三拍循环：下回合算力 -1 → 攻击 14 且下回合算力 -1 → 同样再打一次。
 *  对付它要么用免费牌，要么在它扣费前打足伤害。
 */
class ComputePlundererRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 125;
    static constexpr int ATTACK = 14;

    explicit ComputePlundererRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H
