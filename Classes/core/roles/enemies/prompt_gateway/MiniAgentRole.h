// Classes/core/roles/enemies/prompt_gateway/MiniAgentRole.h
// 1271 小型代理。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1271 小型代理（Mini Agent）：代理叛乱者召唤的爪牙。
 *
 *  额度 12，每回合固定攻击 3。它是爪牙：只要场上还有非爪牙活着，
 *  打光它不算赢，所以战斗流程不能把它当胜利条件。
 */
class MiniAgentRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 12;
    static constexpr int ATTACK = 3;

    explicit MiniAgentRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    bool isMinion() const override { return true; }

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H
