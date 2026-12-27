// Classes/core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.cpp
#include "core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.h"

CacheSlimeMediumRole::CacheSlimeMediumRole(int maxHealth)
    : Enemy(RoleIdEnum::CACHE_SLIME_M, "缓存黏体·中", maxHealth) {}

// 把首回合映射到余数 0，可以直接判断本轮是否塞牌。没有独立历史时无需为每只怪再存一份奇偶标记。
void CacheSlimeMediumRole::rollIntent(BattleField& field, int) {
    // 「黏糊射击 → 团块射击」交替，第 1 回合是黏糊射击。
    // turn 从 1 开始，所以减 1 之后偶数回合（turn 1、3、5…）都是黏糊射击。
    if ((field.turn - 1) % 2 == 0) {
        setIntent(Intent::addCards(CardIdEnum::SLIME, GOOP_CARDS));
    } else {
        setIntent(Intent::attack(CLUMP_DAMAGE));
    }
}

std::string CacheSlimeMediumRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/CacheSlimeMedium/portrait.png";
}

const char* CacheSlimeMediumRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/CacheSlimeMedium/sheets/animations.plist";
}
