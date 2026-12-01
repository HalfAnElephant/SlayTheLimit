// Classes/core/roles/TokenLeechRole.cpp
#include "core/roles/TokenLeechRole.h"

TokenLeechRole::TokenLeechRole()
    : Enemy(RoleIdEnum::TOKEN_LEECH, "Token 吸血虫", 50) {}

void TokenLeechRole::rollIntent(int turn) {
    // 第 3、6、9…回合防御，给 0 号位的敌人加 6 点格挡；其余回合攻击。
    if (turn % 3 == 0) {
        setIntent(Intent::defend(6, 0));
    } else {
        setIntent(Intent::attack(7));
    }
}

std::string TokenLeechRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
