// Classes/core/roles/enemies/compute_furnace/QuotaAuditorRole.h
// 3001 配额审计官。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 阶段与倒计时共同决定下一招，生命变化还可能在回合中改变阶段。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 3001 配额审计官（Quota Auditor）：算力熔炉的章节 Boss。
 *
 *  额度 210，两个阶段：
 *
 *    阶段一  三拍循环里一次扣 1 算力，其余两次攻击 16。
 *    阶段二  攻击升到 19，并启动 7 次有效行动的倒计时；
 *            归零后下一回合预告「立即终止运行」。
 *
 *  玩家每回合打出 4 张或更多牌，它还会施加缠结。
 *  转阶段那次眩晕不消耗倒计时。
 */
class QuotaAuditorRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 210;

    // 阶段一 / 阶段二的攻击值。
    static constexpr int ATTACK_PHASE_ONE = 16;
    static constexpr int ATTACK_PHASE_TWO = 19;

    // 阶段二的倒计时：7 次有效行动后终止。
    static constexpr int AUDIT_TURNS = 7;

    // 玩家单回合出牌达到这个数就会被缠结。
    static constexpr int PUNISH_CARDS = 4;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit QuotaAuditorRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换，并启动倒计时。 */
    void onHealthLost() override;

    /** @brief 行动后消耗倒计时，并检查玩家是否出牌过多。 */
    void takeTurn(BattleField& field) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    int getPhase() const { return phase; }

    std::string describeMechanic() const override;

   // phase、phaseTurn、countdown 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phase = 1;
    int phaseTurn = 0;
    int countdown = -1;  // -1 表示没有倒计时
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H
