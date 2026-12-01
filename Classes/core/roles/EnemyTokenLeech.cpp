// Classes/core/roles/EnemyTokenLeech.cpp
#include "core/roles/EnemyTokenLeech.h"

TokenLeechRole::TokenLeechRole()
    : Enemy(RoleId::kTokenLeech, "Token 吸血虫", 50) {}

void TokenLeechRole::RollIntent(int turn) {
    // 第 3、6、9…回合防御，给 0 号位的敌人加 6 点格挡；其余回合攻击。
    if (turn % 3 == 0) {
        SetIntent(Intent::Defend(6, 0));
    } else {
        SetIntent(Intent::Attack(7));
    }
}

std::string TokenLeechRole::SpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
