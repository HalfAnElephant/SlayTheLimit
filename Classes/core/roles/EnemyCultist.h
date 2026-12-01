// Classes/core/roles/EnemyCultist.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMY_CULTIST_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMY_CULTIST_H_

#include "core/Role.h"

namespace core {

/** @brief 邪教徒：50 血，敌人。 */
class CultistRole final : public Role {
 public:
  CultistRole();
  bool IsEnemy() const override;
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMY_CULTIST_H_
