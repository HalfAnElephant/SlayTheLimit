// Classes/core/roles/enemies/prompt_gateway/GatekeeperRole.h
// 1004 入口守门员。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 阶段变化后攻击附加的限制也会改变，转阶段需要响应实际掉血。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1004 入口守门员（The Gatekeeper）：请求入口的章节 Boss。
 *
 *  额度 150，两个阶段，切换点由自己的额度决定：
 *
 *    阶段一  昏眩 1 → 攻击 10 → 攻击 10
 *    阶段二  12 伤 + 缠结 1 → 6×2 → 6×2
 *
 *  额度掉到一半以下时当场转阶段：意图立刻变成「眩晕」，
 *  下一次出招由回合开始时的 rollIntent 重新决定。
 */
class GatekeeperRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 150;

    // 阶段一：攻击 10。
    static constexpr int ATTACK = 10;

    // 阶段二：12 伤 + 缠结 1。
    static constexpr int ENTANGLE_ATTACK = 12;
    static constexpr int ENTANGLE_STACKS = 1;

    // 阶段二：6×2。
    static constexpr int MULTI_DAMAGE = 6;
    static constexpr int MULTI_HITS = 2;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit GatekeeperRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换。
     *
     *  放在掉血的当场而不是回合开始，玩家打进阶段的那张牌结算完
     *  就能看到意图变成「眩晕」。
     */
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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H
