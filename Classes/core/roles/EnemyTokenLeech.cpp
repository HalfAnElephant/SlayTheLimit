// Classes/core/roles/EnemyTokenLeech.cpp
#include "core/roles/EnemyTokenLeech.h"

namespace core {

TokenLeechRole::TokenLeechRole() : Role(RoleId::kTokenLeech, "Token 吸血虫", 50) {}

bool TokenLeechRole::IsEnemy() const { return true; }

std::string TokenLeechRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
