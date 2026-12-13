// Classes/core/roles/enemies/noise_overgrowth/CacheSlimeSmallRole.h
// 1121 缓存黏体·小。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_SMALL_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_SMALL_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1121 缓存黏体·小（Cache Slime S）。
 *
 *  血量低但会污染牌库：
 *    冲撞  3 点伤害
 *    黏液  往弃牌堆洗入 1 张「黏液」
 *
 *  首回合在「冲撞 / 黏液」之间等概率起手，之后两招永久交替。
 *  先手随机意味着同一个遭遇每次打起来节奏都不一样。
 */
class CacheSlimeSmallRole final : public Enemy {
   public:
    // 额度区间 11-15，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 11;
    static constexpr int MAX_MAX_HEALTH = 15;
    static constexpr int TACKLE_DAMAGE = 3;  // 冲撞
    static constexpr int GOOP_CARDS = 1;     // 黏液洗入张数

    explicit CacheSlimeSmallRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(nextMove)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 1 || state[0] < -1 || state[0] > 1) return false;
        nextMove = static_cast<int>(state[0]);
        return true;
    }

   private:
    int nextMove = -1;  // -1 未定；0 冲撞，1 黏液
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_CACHE_SLIME_SMALL_ROLE_H
