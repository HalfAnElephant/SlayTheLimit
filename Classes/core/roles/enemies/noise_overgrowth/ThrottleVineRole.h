// Classes/core/roles/enemies/noise_overgrowth/ThrottleVineRole.h
// 1211 限流藤蔓。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_THROTTLE_VINE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_THROTTLE_VINE_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1211 限流藤蔓（Throttle Vine）：用「缠结」拖慢你的出牌节奏。
 *
 *  三招死循环：挥击 → 紧绕藤蔓 → 大啃。
 *    挥击     6×2 伤害（共 12）
 *    紧绕藤蔓 8 伤害 + 1 层缠结
 *    大啃     16 伤害
 *
 *  它的威胁不在伤害，而在「缠结」：攻击牌 +1 费，持续一回合。
 *  每三回合给一次，等于每三回合就有一个回合打不出原本的费用曲线——
 *  手牌里攻击牌多的时候，这个回合基本只能打一张。
 *
 *  对策是留一张防御牌或者攒够能量过牌，别让缠结那一回合卡住整套连招。
 *
 *  血量 61，困难池单只出现。
 */
class ThrottleVineRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 61;

    static constexpr int SWIPE_DAMAGE = 6;    // 挥击每段伤害
    static constexpr int SWIPE_HITS = 2;      // 挥击段数（共 12）
    static constexpr int GRASP_DAMAGE = 8;    // 紧绕藤蔓伤害
    static constexpr int GRASP_ENTANGLE = 1;  // 紧绕藤蔓给的缠结层数
    static constexpr int CHOMP_DAMAGE = 16;   // 大啃

    explicit ThrottleVineRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_THROTTLE_VINE_ROLE_H
