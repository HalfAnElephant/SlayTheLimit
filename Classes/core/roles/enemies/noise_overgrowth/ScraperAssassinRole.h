// Classes/core/roles/enemies/noise_overgrowth/ScraperAssassinRole.h
// 1232 抓取刺客。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_ASSASSIN_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_ASSASSIN_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1232 抓取刺客（Scraper Assassin）：只会一招，但一招就够疼。
 *
 *  每回合都是「致命射击」10 点伤害，没有任何变化。
 *
 *  这是整层唯一一只「意图永远不变」的怪。写成一个类看起来有点浪费，
 *  但它的价值在数值：18-23 血配每回合 10 点输出，玩家必须优先处理，
 *  否则三回合就被打穿。把它和斧手放在同一个编队里，取舍才有意义。
 */
class ScraperAssassinRole final : public Enemy {
   public:
    // 额度区间 18-23。
    static constexpr int MIN_MAX_HEALTH = 18;
    static constexpr int MAX_MAX_HEALTH = 23;
    static constexpr int KILLSHOT_DAMAGE = 10;  // 致命射击

    explicit ScraperAssassinRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_SCRAPER_ASSASSIN_ROLE_H
