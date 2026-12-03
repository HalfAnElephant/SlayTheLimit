// Classes/core/roles/enemies/noise_overgrowth/ScraperBruteRole.h
// 1233 抓取暴徒。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_BRUTE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_BRUTE_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1233 抓取暴徒（Scraper Brute）：越拖越疼的那种。
 *
 *  两招交替：
 *    殴打  7 点伤害
 *    怒吼  自己 +3 力量
 *
 *  力量是永久累加的，所以它的伤害曲线是 7 → 10 → 10 → 13 → 13 …
 *  和斧手不同，它没有格挡，是纯粹的「你不管我我就滚雪球」。
 *  血量 30-33 也是五只里最高的，拖到后面很难处理。
 */
class ScraperBruteRole final : public Enemy {
   public:
    // 额度区间 30-33。
    static constexpr int MIN_MAX_HEALTH = 30;
    static constexpr int MAX_MAX_HEALTH = 33;
    static constexpr int BEAT_DAMAGE = 7;        // 殴打
    static constexpr int ROAR_STRENGTH = 3;      // 怒吼给的力量

    explicit ScraperBruteRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_BRUTE_ROLE_H
