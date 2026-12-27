// Classes/core/roles/enemies/compute_furnace/IsolatedAgentRole.h
// 3111 孤立代理。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_ISOLATED_AGENT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_ISOLATED_AGENT_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 3111 孤立代理（Isolated Agent）：算力熔炉的普通敌人。
 *
 *  每回合攻击 10；亡语往弃牌堆洗入 1 张晕眩。
 *  它不是爪牙，必须击败才能清场。
 */
class IsolatedAgentRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 45;
    static constexpr int ATTACK = 10;

    explicit IsolatedAgentRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    /** @brief 亡语：往弃牌堆洗入 1 张晕眩。 */
    void onDeath(BattleField& field) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    std::string describeMechanic() const override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_ISOLATED_AGENT_ROLE_H
