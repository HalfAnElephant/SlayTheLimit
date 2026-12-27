// Classes/core/roles/enemies/compute_furnace/OverloadCoreRole.h
// 3131 过载核心。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_OVERLOAD_CORE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_OVERLOAD_CORE_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 3131 过载核心（Overload Core）：算力熔炉的普通敌人。
 *
 *  三拍循环：力量 +3 → 攻击 12 → 攻击 12。
 *  力量会一直累积，拖得越久越疼，所以要尽快解决。
 */
class OverloadCoreRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 65;
    static constexpr int ATTACK = 12;
    static constexpr int STRENGTH = 3;

    explicit OverloadCoreRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_OVERLOAD_CORE_ROLE_H
