// Classes/core/roles/enemies/noise_overgrowth/CacheSlimeSmallRole.cpp
#include "core/roles/enemies/noise_overgrowth/CacheSlimeSmallRole.h"

CacheSlimeSmallRole::CacheSlimeSmallRole(int maxHealth)
    : Enemy(RoleIdEnum::CACHE_SLIME_S, "缓存黏体·小", maxHealth) {}

void CacheSlimeSmallRole::rollIntent(BattleField& field, int) {
    // 首回合在「冲撞 / 黏液」之间等概率，之后两招永久交替。
    if (nextMove < 0) {
        nextMove = nextRandom(field, 2);
    }
    if (nextMove == 0) {
        setIntent(Intent::attack(TACKLE_DAMAGE));
    } else {
        setIntent(Intent::addCards(CardIdEnum::SLIME, GOOP_CARDS));
    }
    nextMove = 1 - nextMove;  // 下回合换另一招
}

std::string CacheSlimeSmallRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/CacheSlimeSmall/portrait.png";
}

const char* CacheSlimeSmallRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/CacheSlimeSmall/sheets/animations.plist";
}
