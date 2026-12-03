// Classes/core/roles/enemies/noise_overgrowth/CacheSlimeMediumRole.h
// 1122 缓存黏体（中）。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_MEDIUM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_MEDIUM_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1122 缓存黏体（中）（Cache Slime (M)）。
 *
 *  固定两招交替，节奏完全可预测：
 *    黏糊射击  往弃牌堆洗入 2 张「黏液」
 *    团块射击  8 点伤害
 *
 *  第 1 回合是黏糊射击，之后「黏糊射击 → 团块射击」交替。
 *  也就是说玩家有两回合的准备时间来处理塞进来的牌。
 */
class CacheSlimeMediumRole final : public Enemy {
   public:
    // 额度区间 32-35，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 32;
    static constexpr int MAX_MAX_HEALTH = 35;
    static constexpr int GOOP_CARDS = 2;    // 黏糊射击洗入张数
    static constexpr int CLUMP_DAMAGE = 8;  // 团块射击

    explicit CacheSlimeMediumRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_MEDIUM_ROLE_H
