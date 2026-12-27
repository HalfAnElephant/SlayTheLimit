// Classes/core/roles/enemies/context_archive/SafetyReviewerRole.h
// 2131 安全审查员。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 虚弱影响玩家，攻击附带的格挡则保护自身，一个策略需要表达两种作用方向。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 2131 安全审查员（Safety Reviewer）：上下文档案库的普通敌人。
 *
 *  三拍循环：虚弱 2 → 攻击 10 + 缓存 7 → 攻击 10 + 缓存 7。
 *  它出手后会自己架起缓存，所以要先把那层缓存打掉再谈输出。
 */
class SafetyReviewerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 55;
    static constexpr int ATTACK = 10;
    static constexpr int BLOCK = 7;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit SafetyReviewerRole(int maxHealth = MAX_HEALTH);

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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H
