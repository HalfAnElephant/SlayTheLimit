// Classes/core/roles/enemies/noise_overgrowth/CacheSlimeMediumRole.cpp
#include "core/roles/enemies/noise_overgrowth/CacheSlimeMediumRole.h"

CacheSlimeMediumRole::CacheSlimeMediumRole(int maxHealth)
    : Enemy(RoleIdEnum::CACHE_SLIME_M, "缓存黏体（中）", maxHealth) {}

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
    // TODO: 缓存黏体的立绘还没画，先借请求噪声团的图占位。
    return "characters/NoiseSwarm/portrait.png";
}

const char* CacheSlimeMediumRole::getAnimationFile() const {
    return "characters/NoiseSwarm/sheets/animations.plist";
}
