// Classes/core/roles/TokenLeechRole.cpp
#include "core/roles/TokenLeechRole.h"

TokenLeechRole::TokenLeechRole()
    : Enemy(RoleIdEnum::TOKEN_LEECH, "Token 吸血虫", 50) {}

void TokenLeechRole::rollIntent(int turn) {
    if (turn % 3 == 0) {
        setIntent(Intent::defend(6, 0));
    } else {
        setIntent(Intent::attack(7));
    }
}

std::string TokenLeechRole::getSpritePath() const {
    return "characters/TokenLeech/portrait.png";
}
