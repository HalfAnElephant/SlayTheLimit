// Classes/core/roles/EnemySlime.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMY_SLIME_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMY_SLIME_H_

#include "core/Role.h"

namespace core {

/** @brief 史莱姆：30 血，敌人。 */
class SlimeRole final : public Role {
 public:
  SlimeRole();
  bool IsEnemy() const override;
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMY_SLIME_H_
