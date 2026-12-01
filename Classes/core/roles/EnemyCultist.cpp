// Classes/core/roles/EnemyCultist.cpp
#include "core/roles/EnemyCultist.h"

namespace core {

CultistRole::CultistRole() : Role(RoleId::kCultist, u8"邪教徒", 50) {}

bool CultistRole::IsEnemy() const { return true; }

const char* CultistRole::SpritePath() const {
  return "characters/enemies/cultist.png";
}

}  // namespace core
