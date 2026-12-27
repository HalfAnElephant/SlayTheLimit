// Classes/core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.h
// 1261 限流执行器。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 三拍中先限制出牌再攻击，当前节拍随该实例推进。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1261 限流执行器（Throttle Enforcer）：请求入口的普通敌人。
 *
 *  三拍循环：昏眩 1 → 攻击 8 → 攻击 8。
 *  昏眩限制玩家下一行动回合最多打 1 张牌。
 */
class ThrottleEnforcerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 42;
    static constexpr int ATTACK = 8;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ThrottleEnforcerRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   // phaseTurn 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_ENFORCER_ROLE_H
