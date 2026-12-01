// Classes/core/roles/EnemySlime.cpp
#include "core/roles/EnemySlime.h"

namespace core {

SlimeRole::SlimeRole() : Role(RoleId::kSlime, u8"史莱姆", 30) {}

bool SlimeRole::IsEnemy() const { return true; }

const char* SlimeRole::SpritePath() const {
  return "characters/enemies/slime.png";
}

}  // namespace core
