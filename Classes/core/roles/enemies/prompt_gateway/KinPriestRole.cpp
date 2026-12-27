// Classes/core/roles/enemies/prompt_gateway/KinPriestRole.cpp
#include "core/roles/enemies/prompt_gateway/KinPriestRole.h"

KinPriestRole::KinPriestRole(int maxHealth)
    : Enemy(RoleIdEnum::KIN_PRIEST, "同族神官", maxHealth) {
    // 没有常驻被动：它的强度全在四回合循环和两个信徒身上。
}

// 攻击附带的状态用 BuffTypeEnum 区分，避免按伤害数值猜测附加效果。调整伤害时状态种类仍保持不变。
void KinPriestRole::rollIntent(BattleField& field, int) {
    // 站位对它没影响，第二个参数直接丢掉。
    // 四回合循环，turn 从 1 开始，所以先减 1 再取模。
    switch ((field.turn - 1) % 4) {
        case 0:
            // 脆弱法球：伤害不高，但让玩家的格挡变薄，
            // 后面信徒的伤害会跟着变疼。
            setIntent(Intent::attackAndDebuff(ORB_DAMAGE, BuffTypeEnum::VULNERABLE,
                                              ORB_DEBUFF_STACKS));
            break;

        case 1:
            // 虚弱法球：直接压玩家的输出，
            // 和脆弱一前一后，把玩家这两回合的效率都削掉一截。
            setIntent(Intent::attackAndDebuff(ORB_DAMAGE, BuffTypeEnum::WEAK,
                                              ORB_DEBUFF_STACKS));
            break;

        case 2:
            // 灵魂光束：3×3。分三段打，格挡要分开吃，所以不能合并成 9。
            setIntent(Intent::attackMulti(SOUL_BEAM_DAMAGE, SOUL_BEAM_HITS));
            break;

        default:
            // 黑暗仪式：+2 力量。这是循环里唯一的空档，
            // 玩家可以趁这一回合全力输出或清信徒。
            setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, RITUAL_STRENGTH));
            break;
    }
}

std::string KinPriestRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/KinPriest/portrait.png";
}

const char* KinPriestRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/KinPriest/sheets/animations.plist";
}
