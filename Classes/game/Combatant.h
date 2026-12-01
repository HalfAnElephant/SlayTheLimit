#pragma once

#include <algorithm>

/** @brief 保存参战单位的额度和缓存，并统一处理伤害吸收与额度扣除。 */
class Combatant {
   public:
    explicit Combatant(int quota) : quota(quota) {}

    int getQuota() const { return quota; }
    int getCache() const { return cache; }
    void clearCache() { cache = 0; }
    void gainCache(int amount) { cache += amount; }

    int takeDamage(int damage) {
        const int blocked = std::min(damage, cache);
        cache -= blocked;
        const int lost = std::min(quota, damage - blocked);
        quota -= lost;
        return lost;
    }

   private:
    int quota;
    int cache = 0;  // 格挡值
};
