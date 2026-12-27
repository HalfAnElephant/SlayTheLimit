// Classes/core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.cpp
#include "core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.h"

CacheSlimeSmallRole::CacheSlimeSmallRole(int maxHealth)
    : Enemy(RoleIdEnum::CACHE_SLIME_S, "缓存黏体·小", maxHealth) {}

// 负值区分尚未抽签与招式 0。只有确定值为 0 或 1 后，1 减当前值才等价于切换招式。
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
    return "characters/enemies/prompt_gateway/CacheSlimeSmall/portrait.png";
}

const char* CacheSlimeSmallRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/CacheSlimeSmall/sheets/animations.plist";
}
