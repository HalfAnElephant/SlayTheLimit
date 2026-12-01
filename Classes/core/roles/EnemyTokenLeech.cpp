// Classes/core/roles/EnemyTokenLeech.cpp
#include "core/roles/EnemyTokenLeech.h"

TokenLeechRole::TokenLeechRole()
    : Enemy(RoleId::kTokenLeech, "Token 吸血虫", 50, 1) {}

std::string TokenLeechRole::SpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
