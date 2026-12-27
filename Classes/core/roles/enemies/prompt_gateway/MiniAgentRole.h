// Classes/core/roles/enemies/prompt_gateway/MiniAgentRole.h
// 1271 小型代理。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 是可被召出的独立参战者，有自己的攻击意图与生命。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1271 小型代理（Mini Agent）：代理叛乱者召唤的爪牙。
 *
 *  额度 12，每回合固定攻击 3。它是爪牙：只要场上还有非爪牙活着，
 *  打光它不算赢，所以战斗流程不能把它当胜利条件。
 */
class MiniAgentRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 12;
    static constexpr int ATTACK = 3;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit MiniAgentRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    bool isMinion() const override { return true; }

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   // phaseTurn 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_MINI_AGENT_ROLE_H
