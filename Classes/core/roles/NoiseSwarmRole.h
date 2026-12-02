// Classes/core/roles/NoiseSwarmRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H

#include "core/roles/BaseRole.h"

/** @brief 请求噪声团：30 血，敌人。 */
class NoiseSwarmRole final : public BaseRole {
   public:
    NoiseSwarmRole();
    bool isEnemy() const override;
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/NoiseSwarm/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_NOISE_SWARM_ROLE_H
