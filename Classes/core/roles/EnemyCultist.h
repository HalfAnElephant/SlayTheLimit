// Classes/core/roles/EnemyCultist.h
#pragma once

#include "core/Role.h"

namespace core {

/** @brief 邪教徒：50 血，敌人。 */
class CultistRole final : public Role {
 public:
  CultistRole();
  bool IsEnemy() const override;
  const char* SpritePath() const override;
};

}  // namespace core
