// Classes/core/roles/enemies/noise_overgrowth/ContextCrawlerRole.h
// 1141 上下文蠕虫。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CONTEXT_CRAWLER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CONTEXT_CRAWLER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1141 上下文蠕虫（Context Crawler）。
 *
 *  起手一发，之后进入三回合循环：
 *    第 1 回合  酸液黏球 4 伤害
 *    之后       吸气 → 酸液黏球 → 酸液黏球 → 吸气 → …
 *
 *  吸气 +7 力量且不衰减，所以这是一只「越拖越疼」的怪：
 *  它的伤害会从 4 一路涨到 11、18、25……每三回合跳一次。
 *  拖得越久越难收，属于典型的 DPS 检测。
 */
class ContextCrawlerRole final : public Enemy {
   public:
    // 额度区间 55-57，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 55;
    static constexpr int MAX_MAX_HEALTH = 57;
    static constexpr int GOOP_DAMAGE = 4;      // 酸液黏球
    static constexpr int INHALE_STRENGTH = 7;  // 吸气给的力量

    explicit ContextCrawlerRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CONTEXT_CRAWLER_ROLE_H
