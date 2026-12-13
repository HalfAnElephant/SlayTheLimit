// Classes/core/roles/enemies/noise_overgrowth/KinFollowerRole.cpp
#include "core/roles/enemies/noise_overgrowth/KinFollowerRole.h"

KinFollowerRole::KinFollowerRole(int maxHealth)
    : Enemy(RoleIdEnum::KIN_FOLLOWER, "同族信徒", maxHealth) {
    // 没有常驻被动：它和神官一样，强度全在循环里。
}

void KinFollowerRole::rollIntent(BattleField& field, int) {
    // 站位对它没影响，第二个参数直接丢掉。
    // 三回合循环，turn 从 1 开始，所以先减 1 再取模。
    switch ((field.turn - 1) % 3) {
        case 0:
            // 快斩：单段 5 点。数值不高，但两只信徒一起打就是 10 点。
            setIntent(Intent::attack(QUICK_SLASH_DAMAGE));
            break;

        case 1:
            // 回旋镖：2×2。分两段打，格挡薄的回合会多掉血。
            setIntent(Intent::attackMulti(BOOMERANG_DAMAGE, BOOMERANG_HITS));
            break;

        default:
            // 力量之舞：+2 力量。信徒每三回合涨一次力量，
            // 玩家放着不管的话，它们的快斩会越来越疼。
            setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, POWER_DANCE_STRENGTH));
            break;
    }
}

std::string KinFollowerRole::getSpritePath() const {
    return "characters/enemies/noise_overgrowth/KinFollower/portrait.png";
}

const char* KinFollowerRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/KinFollower/sheets/animations.plist";
}
