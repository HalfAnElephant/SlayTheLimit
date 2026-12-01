// Classes/core/roles/NoiseSwarmRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H

#include "core/Enemy.h"

/** @brief 请求噪声团：30 血，敌人。 */
class NoiseSwarmRole final : public Enemy {
   public:
    NoiseSwarmRole();
    void rollIntent(int turn) override;
    std::string getSpritePath() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
