// Classes/core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.h
// 1261 限流执行器。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1261 限流执行器（Throttle Enforcer）：请求入口的普通敌人。
 *
 *  三拍循环：昏眩 1 → 攻击 8 → 攻击 8。
 *  昏眩限制玩家下一行动回合最多打 1 张牌。
 */
class ThrottleEnforcerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 42;
    static constexpr int ATTACK = 8;

    explicit ThrottleEnforcerRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H
