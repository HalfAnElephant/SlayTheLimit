// Classes/core/roles/EnemyCultist.cpp
#include "core/roles/EnemyCultist.h"

namespace core {

CultistRole::CultistRole() : Role(RoleId::kCultist, "Token 吸血虫", 50) {}

bool CultistRole::IsEnemy() const { return true; }

std::string CultistRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
