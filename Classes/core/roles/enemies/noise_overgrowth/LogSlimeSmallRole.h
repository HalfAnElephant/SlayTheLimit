// Classes/core/roles/enemies/noise_overgrowth/LogSlimeSmallRole.h
// 1123 日志黏体（小）。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_LOG_SLIME_SMALL_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_LOG_SLIME_SMALL_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1123 日志黏体（小）（Log Slime (S)）。
 *
 *  全场最单纯的一只：每回合都只会冲撞，4 点伤害。
 *  额度也只有 7-11，属于「打掉就完事」的填充怪。
 */
class LogSlimeSmallRole final : public Enemy {
   public:
    // 额度区间 7-11，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 7;
    static constexpr int MAX_MAX_HEALTH = 11;
    static constexpr int TACKLE_DAMAGE = 4;  // 冲撞

    explicit LogSlimeSmallRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_LOG_SLIME_SMALL_ROLE_H
