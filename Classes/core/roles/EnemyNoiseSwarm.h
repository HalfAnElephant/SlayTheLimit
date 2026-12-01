// Classes/core/roles/EnemyNoiseSwarm.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMY_NOISE_SWARM_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMY_NOISE_SWARM_H_

#include "core/Role.h"

namespace core {

/** @brief 请求噪声团：30 血，敌人。 */
class NoiseSwarmRole final : public Role {
 public:
  NoiseSwarmRole();
  bool IsEnemy() const override;
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMY_NOISE_SWARM_H_
