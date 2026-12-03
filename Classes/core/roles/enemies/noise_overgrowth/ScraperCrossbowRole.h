// Classes/core/roles/enemies/noise_overgrowth/ScraperCrossbowRole.h
// 1234 抓取弩手。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_CROSSBOW_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_CROSSBOW_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1234 抓取弩手（Scraper Crossbow）：装填一回合，然后打一发大的。
 *
 *  两招交替：
 *    装填    3 点格挡
 *    射击！  14 点伤害
 *
 *  节奏非常清楚：奇数回合它在装填，玩家可以放心输出；
 *  偶数回合那 14 点砸下来，要么用格挡吃掉，要么硬吃。
 *
 *  「装填」的格挡是给自己加的，所以用 defend 意图并把自己的站位传进去——
 *  这是本组唯一需要用到 slot 参数的怪。
 */
class ScraperCrossbowRole final : public Enemy {
   public:
    // 额度区间 18-21。
    static constexpr int MIN_MAX_HEALTH = 18;
    static constexpr int MAX_MAX_HEALTH = 21;
    static constexpr int RELOAD_BLOCK = 3;   // 装填
    static constexpr int FIRE_DAMAGE = 14;   // 射击！

    explicit ScraperCrossbowRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_CROSSBOW_ROLE_H
