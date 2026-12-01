// Classes/core/roles/TokenLeechRole.cpp
#include "core/roles/TokenLeechRole.h"

TokenLeechRole::TokenLeechRole()
    : BaseRole(RoleIdEnum::TOKEN_LEECH, "Token 吸血虫", 50) {}

bool TokenLeechRole::isEnemy() const {
    return true;
}

std::string TokenLeechRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
