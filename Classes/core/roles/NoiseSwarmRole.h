// Classes/core/roles/NoiseSwarmRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H

#include "core/BaseRole.h"

/** @brief 请求噪声团：30 血，敌人。 */
class NoiseSwarmRole final : public BaseRole {
   public:
    NoiseSwarmRole();
    bool isEnemy() const override;
    std::string getSpritePath() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
