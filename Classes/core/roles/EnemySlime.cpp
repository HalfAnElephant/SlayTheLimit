// Classes/core/roles/EnemySlime.cpp
#include "core/roles/EnemySlime.h"

namespace core {

SlimeRole::SlimeRole() : Role(RoleId::kSlime, "史莱姆", 30) {}

bool SlimeRole::IsEnemy() const { return true; }

std::string SlimeRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
