// Classes/core/roles/enemies/context_archive/CuratorRole.h
// 2001 档案馆主。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 通过阶段和节拍组合污染、封存等意图，生命变化会影响后续选招。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 2001 档案馆主（The Curator）：上下文档案库的章节 Boss。
 *
 *  额度 210，两个阶段，切换点由自己的额度决定：
 *
 *    阶段一  抽牌堆污染 2 张伤口 → 封存 1 张 → 攻击 16
 *    阶段二  抽牌堆污染 3 张伤口 → 封存 2 张 → 复制上一张牌的基础效果
 *
 *  额度掉到一半以下时清掉自身的虚弱、易伤和中毒，然后进入阶段二。
 */
class CuratorRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 210;

    // 阶段一 / 阶段二的攻击值。
    static constexpr int ATTACK = 16;

    // 阶段一 / 阶段二各自污染抽牌堆的伤口张数。
    static constexpr int POLLUTE_PHASE_ONE = 2;
    static constexpr int POLLUTE_PHASE_TWO = 3;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit CuratorRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换，并清掉身上的负面状态。 */
    void onHealthLost() override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    int getPhase() const { return phase; }

    std::string describeMechanic() const override;

   // phase、phaseTurn 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phase = 1;
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H
