// Classes/core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.h
// 3121 并发调度器。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 3121 并发调度器（Concurrent Scheduler）：算力熔炉的普通敌人。
 *
 *  三拍循环：缠结 1 → 5×2 → 5×2。
 *  缠结提高的是攻击牌的费用，不是所有牌的费用。
 */
class ConcurrentSchedulerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 60;
    static constexpr int MULTI_DAMAGE = 5;
    static constexpr int MULTI_HITS = 2;

    explicit ConcurrentSchedulerRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H
