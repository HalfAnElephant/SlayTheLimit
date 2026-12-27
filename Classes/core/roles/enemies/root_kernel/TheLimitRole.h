// Classes/core/roles/enemies/root_kernel/TheLimitRole.h
// 4001 限界塔。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ROOT_KERNEL_THE_LIMIT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ROOT_KERNEL_THE_LIMIT_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 阶段、倒计时与受伤回调协作，转阶段眩晕会影响终止时间。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 4001 限界塔（The Limit）：根内核的最终 Boss。
 *
 *  额度 285，三个阶段，按额度三等分切换：
 *
 *    阶段一  昏眩 1 或 17 伤 + 下回合扣 1 算力。
 *    阶段二  复制上一张牌或污染 3 张伤口。
 *    阶段三  8×3，并启动 5 次有效行动的倒计时；
 *            归零后下一回合预告「立即终止运行」。
 *
 *  立即终止绕过缓存和缓冲，只能靠倒计时之前把它打死。
 */
class TheLimitRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 285;

    // 阶段一的 17 伤 + 扣 1 算力。
    static constexpr int PRESSURE_ATTACK = 17;

    // 阶段三的 8×3。
    static constexpr int MULTI_DAMAGE = 8;
    static constexpr int MULTI_HITS = 3;

    // 阶段三的倒计时：5 次有效行动后终止。
    static constexpr int ROOT_TURNS = 5;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit TheLimitRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换，进入阶段三时启动倒计时。 */
    void onHealthLost() override;

    /** @brief 行动后消耗倒计时。 */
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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ROOT_KERNEL_THE_LIMIT_ROLE_H
