// Classes/core/roles/enemies/prompt_gateway/RogueAgentRole.h
// 1014 代理叛乱者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1014 代理叛乱者（Rogue Agent）：请求入口的精英。
 *
 *  额度 95。场上只有它自己时先召唤一只小型代理，之后每轮攻击 8。
 *  出手前场上还有存活的小型代理，就额外获得 4 点缓存；
 *  存活代理少于 2 只时再补一只。新补位的代理当轮不算数。
 */
class RogueAgentRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 95;
    static constexpr int ATTACK = 8;
    static constexpr int BLOCK = 4;
    static constexpr int MAX_ASSISTANTS = 2;

    explicit RogueAgentRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    /** @brief 攻击后的补位与强化。
     *
     *  强化按出手瞬间的存活随从判定，新召唤的那只下一轮才生效。
     */
    void takeTurn(BattleField& field) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    std::string describeMechanic() const override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H
