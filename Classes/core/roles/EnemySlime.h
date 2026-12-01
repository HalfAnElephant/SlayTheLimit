// Classes/core/roles/EnemySlime.h
#pragma once

#include "core/Role.h"

namespace core {

/** @brief 史莱姆：30 血，敌人。 */
class SlimeRole final : public Role {
 public:
  SlimeRole();
  bool IsEnemy() const override;
  const char* SpritePath() const override;
};

}  // namespace core
