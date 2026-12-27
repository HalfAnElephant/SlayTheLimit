// Classes/core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.h
// 3121 并发调度器。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 先缠绕再进行多段攻击，招式由本体的阶段回合决定。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 3121 并发调度器（Concurrent Scheduler）：算力熔炉的普通敌人。
 *
 *  三拍循环：缠结 1 → 5×2 → 5×2。
 *  缠结提高的是攻击牌的费用，不是所有牌的费用。
 */
class ConcurrentSchedulerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 60;
    static constexpr int MULTI_DAMAGE = 5;
    static constexpr int MULTI_HITS = 2;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ConcurrentSchedulerRole(int maxHealth = MAX_HEALTH);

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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_CONCURRENT_SCHEDULER_ROLE_H
