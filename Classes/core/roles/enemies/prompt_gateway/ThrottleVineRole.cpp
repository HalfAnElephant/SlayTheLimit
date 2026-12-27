// Classes/core/roles/enemies/prompt_gateway/ThrottleVineRole.cpp
#include "core/roles/enemies/prompt_gateway/ThrottleVineRole.h"

ThrottleVineRole::ThrottleVineRole(int maxHealth)
    : Enemy(RoleIdEnum::THROTTLE_VINE, "限流藤蔓", maxHealth) {}

// 不同招式用不同工厂表达。多段攻击的第二个参数表示次数，附带减益则需要状态类型，分开构造更便于检查。
void ThrottleVineRole::rollIntent(BattleField& field, int) {
    // 站位对它没影响，第二个参数直接丢掉。
    //
    // 三招死循环：挥击 → 紧绕藤蔓 → 大啃。
    // turn 从 1 开始，所以先减 1 再取模。
    switch ((field.turn - 1) % 3) {
        case 0:
            // 挥击：6×2。分两段打，格挡要分开吃，所以不能合并成一次 12。
            setIntent(Intent::attackMulti(SWIPE_DAMAGE, SWIPE_HITS));
            break;

        case 1:
            // 紧绕藤蔓：8 伤害 + 1 层缠结。
            // 缠结是给玩家的减益，走 attackAndDebuff 才能传到玩家身上。
            //
            // 1 层就够撑一个回合：敌人是在自己的行动阶段上缠结的，
            // 紧接着的玩家 decayBuffs 里，decayAtTurnEnd 发现
            // 「全是本轮新加的层」不会减，于是它完整活到玩家下一个回合，
            // 那个回合结束时才被减掉。
            setIntent(Intent::attackAndDebuff(GRASP_DAMAGE, BuffTypeEnum::ENTANGLE,
                                              GRASP_ENTANGLE));
            break;

        default:
            // 大啃：16 点，本层最重的一口。
            setIntent(Intent::attack(CHOMP_DAMAGE));
            break;
    }
}

std::string ThrottleVineRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/ThrottleVine/portrait.png";
}

const char* ThrottleVineRole::getAnimationFile() const {
    // 有专属帧动画，五套齐全。
    // 静态立绘仍然保留：动画文件缺失时 AnimatedRoleSprite 会退回它。
    return "characters/enemies/prompt_gateway/ThrottleVine/sheets/"
           "animations.plist";
}
