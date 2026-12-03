// Classes/core/roles/enemies/noise_overgrowth/TokenLeechRole.cpp
#include "core/roles/enemies/noise_overgrowth/TokenLeechRole.h"

TokenLeechRole::TokenLeechRole(int maxHealth)
    : Enemy(RoleIdEnum::TOKEN_LEECH, "Token 吸血虫", maxHealth) {}

void TokenLeechRole::rollIntent(BattleField& field, int) {
    // 站位对这只怪没有影响，第二个参数直接丢掉。
    //
    // 奇数回合缠身，偶数回合在重击/甩动之间随机，就是文档里的
    // 「缠身 → 重击／甩动（随机）→ 缠身」。
    if (field.turn % 2 == 1) {
        // 紧缠是给玩家的负面状态，所以要传施加者（debuffPlayers 会带 &self），
        // 玩家打死后紧缠就失效。
        setIntent(Intent::debuffPlayers(BuffTypeEnum::CONSTRICT, COIL_CONSTRICT));
        return;
    }

    if (nextRandom(field, 2) == 0) {
        // 重击：7 伤害 + 5 缓存。缓存就是格挡，所以走 attackAndBlock。
        setIntent(Intent::attackAndBlock(SMASH_DAMAGE, SMASH_BLOCK));
    } else {
        setIntent(Intent::attack(THRASH_DAMAGE));
    }
}

std::string TokenLeechRole::getSpritePath() const {
    return "characters/enemies/noise_overgrowth/TokenLeech/portrait.png";
}

const char* TokenLeechRole::getAnimationFile() const {
    // 这只怪有专属帧动画，和请求噪声团一样是完整五套。
    return "characters/enemies/noise_overgrowth/TokenLeech/sheets/animations.plist";
}
