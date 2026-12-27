// Classes/core/roles/enemies/prompt_gateway/RogueAgentRole.h
// 1014 代理叛乱者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 选招判断是否需要召唤，执行时还要按存活随从数决定强化，因此同时覆盖选招和行动。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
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

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit RogueAgentRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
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

   // phaseTurn 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_ROGUE_AGENT_ROLE_H
