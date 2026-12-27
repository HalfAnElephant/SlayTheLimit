// Classes/core/roles/enemies/context_archive/ContextDevourerRole.h
// 2111 上下文吞噬者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 周期性消耗牌堆顶的牌，其余时间攻击，因而需要访问玩家的战斗资源。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 2111 上下文吞噬者（Context Devourer）：上下文档案库的普通敌人。
 *
 *  三拍循环：把抽牌堆顶 2 张移入弃牌堆 → 攻击 11 → 攻击 11。
 *  它吃的是抽牌堆，不是手牌；弃掉的牌之后还会被抽回来。
 */
class ContextDevourerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 52;
    static constexpr int ATTACK = 11;
    static constexpr int DISCARD_TOP = 2;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ContextDevourerRole(int maxHealth = MAX_HEALTH);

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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H
