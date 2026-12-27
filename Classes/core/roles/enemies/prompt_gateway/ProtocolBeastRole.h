// Classes/core/roles/enemies/prompt_gateway/ProtocolBeastRole.h
// 1001 协议巨兽。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PROTOCOL_BEAST_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PROTOCOL_BEAST_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 闸门层数和剩余生命共同影响转阶段，只有回合号不足以确定招式。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1001 协议巨兽（Protocol Beast）。
 *
 *  密林深处那段还在跑的旧协议，早就不该存在了，却一直在自我复写。
 *  额度 252，是本作最厚的一只 Boss。
 *
 *  它有两个阶段，切换点由它自己的额度决定：
 *
 *    阶段一  第 1 回合「跺地」，立起 150 层「横冲直撞」这道闸门；
 *            此后每回合「横冲直撞」（18 伤害 + 2 力量）。
 *            额度一旦掉到闸门层数以下，立刻被击晕、力量清零，进入阶段二。
 *
 *    阶段二  「野兽咆哮 → 踩踏 → 碾碎」三拍循环。
 *
 *  阶段判定写在 onHealthLost 里，也就是「掉血的当场」，
 *  而不是回合开始——玩家把 Boss 打进阶段二的那一张牌，
 *  就应该看到它的意图当场变成眩晕。
 */
class ProtocolBeastRole final : public Enemy {
   public:
    // 额度是固定值，不掷点：Boss 战要能复现。
    static constexpr int MAX_HEALTH = 252;

    // 跺地：阶段一的闸门层数。
    // 它不是「效果强度」，而是阶段切换的阈值——额度降到这个数以下就转阶段。
    static constexpr int CRASH_STACKS = 150;

    // 横冲直撞：18 伤害 + 2 力量。
    static constexpr int PLOW_DAMAGE = 18;
    static constexpr int PLOW_STRENGTH = 2;

    // 踩踏：15 伤害，不附带状态。
    static constexpr int STOMP_DAMAGE = 15;

    // 碾碎：17 伤害 + 3 力量。
    static constexpr int CRUSH_DAMAGE = 17;
    static constexpr int CRUSH_STRENGTH = 3;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ProtocolBeastRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换。
     *
     *  放在这里而不是回合开始，是为了让「打进去」这一下立刻生效：
     *  玩家的牌结算完，意图栏就从「横冲直撞」变成「眩晕」。
     */
    void onHealthLost() override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(inSecondPhase), static_cast<int>(phaseTwoTurn)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 2 || state[0] < 0 || state[0] > 1 || state[1] < 0 || state[1] > 1000000) return false;
        inSecondPhase = static_cast<bool>(state[0]);
        phaseTwoTurn = static_cast<int>(state[1]);
        return true;
    }

   // inSecondPhase、phaseTwoTurn 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    /** @brief 进入阶段二：撤闸门、清力量、当场击晕。 */
    void enterSecondPhase();

    bool inSecondPhase = false;

    // 阶段二走到第几拍。
    // 不用 field.turn 取模：转阶段发生在哪一回合取决于玩家的输出，
    // 是个不确定的绝对回合数，取模会错拍。
    int phaseTwoTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PROTOCOL_BEAST_ROLE_H
