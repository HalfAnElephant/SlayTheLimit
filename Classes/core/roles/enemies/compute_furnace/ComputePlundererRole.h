// Classes/core/roles/enemies/compute_furnace/ComputePlundererRole.h
// 3011 算力掠夺者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 三拍中首拍只施加算力压力，其余拍把压力和伤害合并。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 3011 算力掠夺者（Compute Plunderer）：算力熔炉的精英。
 *
 *  额度 125。三拍循环：下回合算力 -1 → 攻击 14 且下回合算力 -1 → 同样再打一次。
 *  对付它要么用免费牌，要么在它扣费前打足伤害。
 */
class ComputePlundererRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 125;
    static constexpr int ATTACK = 14;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ComputePlundererRole(int maxHealth = MAX_HEALTH);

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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_COMPUTE_PLUNDERER_ROLE_H
