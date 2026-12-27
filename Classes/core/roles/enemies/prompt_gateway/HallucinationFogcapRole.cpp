// Classes/core/roles/enemies/prompt_gateway/HallucinationFogcapRole.cpp
#include "core/roles/enemies/prompt_gateway/HallucinationFogcapRole.h"

HallucinationFogcapRole::HallucinationFogcapRole(int maxHealth)
    : Enemy(RoleIdEnum::HALLUCINATION_FOGCAP, "幻觉菌主", maxHealth) {}

// hasSummoned 防止重复走首次分支，heavyStreak 限制连续重击。只记上一招无法区分连续一次和多次。
void HallucinationFogcapRole::rollIntent(BattleField& field, int) {
    // 站位不影响出招，这里不看 slot。
    if (!hasSummoned) {
        // 第 1 回合：虚幻孢子。召唤位置由战场算，永远接在末尾。
        hasSummoned = true;
        setIntent(Intent::summon(MonsterIdEnum::HALLUCINATION_EYE));
        return;
    }

    bool heavy = false;
    if (!lastWasHeavy) {
        // 头槌之后、以及召唤之后的第一次出手，都必用重击。
        // 这条同时覆盖了「非重击后必重击」和「头槌后必接重击」。
        heavy = true;
    } else if (heavyStreak >= HEAVY_STREAK_LIMIT) {
        // 连续两次重击之后，下一手强制头槌，避免力量无限叠上去。
        heavy = false;
    } else {
        // 重击之后按概率分支：40% 再重击，60% 头槌。
        heavy = nextRandom(field, 100) < HEAVY_HIT_CHANCE;
    }

    if (heavy) {
        ++heavyStreak;
        lastWasHeavy = true;
        // 先打后涨力量：这一下不吃本次才加的力量，
        // 和 Intent::attackAndBuff 的语义一致。
        setIntent(Intent::attackAndBuff(HEAVY_HIT_DAMAGE, BuffTypeEnum::STRENGTH,
                                        HEAVY_HIT_STRENGTH));
    } else {
        heavyStreak = 0;
        lastWasHeavy = false;
        setIntent(Intent::attack(HEADBUTT_DAMAGE));
    }
}

std::string HallucinationFogcapRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/HallucinationFogcap/portrait.png";
}

const char* HallucinationFogcapRole::getAnimationFile() const {
    // 有专属帧动画，和比特啃咬虫一样是完整五套（idle/attack/skill/hurt/die）。
    // 静态立绘仍然保留：动画文件缺失时 AnimatedRoleSprite 会退回它。
    return "characters/enemies/prompt_gateway/HallucinationFogcap/sheets/"
           "animations.plist";
}
