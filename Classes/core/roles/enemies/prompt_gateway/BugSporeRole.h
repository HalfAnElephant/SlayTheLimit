// Classes/core/roles/enemies/prompt_gateway/BugSporeRole.h
// 1161 缺陷孢子。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BUG_SPORE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BUG_SPORE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 首回合有随机分支，后续选招还参考历史，单靠回合号不能复原。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1161 缺陷孢子（Bug Spore）。
 *
 *  三招的随机池，每招都有使用限制：
 *    脆弱孢子 Frail Spores       8 伤害 + 2 层脆弱   冷却 2 回合
 *    猛砸 Smash                  11 伤害             不可连续使用
 *    易伤孢子 Vulnerable Spores  2 层易伤           冷却 3 回合
 *
 *  首回合只在「脆弱孢子 / 猛砸」里二选一；易伤孢子要第 2 次行动才解锁。
 *  之后三招等权重随机，但受各自的冷却约束。
 *
 *  冷却按「用过的回合数」算：第 T 回合用过，第 T + 冷却 回合才能再用。
 */
class BugSporeRole final : public Enemy {
   public:
    // 额度区间 47-49，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 47;
    static constexpr int MAX_MAX_HEALTH = 49;
    static constexpr int FRAIL_SPORES_DAMAGE = 8;      // 脆弱孢子伤害
    static constexpr int FRAIL_SPORES_STACKS = 2;      // 脆弱孢子层数
    static constexpr int SMASH_DAMAGE = 11;            // 猛砸伤害
    static constexpr int VULNERABLE_SPORES_STACKS = 2; // 易伤孢子层数
    static constexpr int FRAIL_COOLDOWN = 2;           // 脆弱孢子冷却
    static constexpr int VULNERABLE_COOLDOWN = 3;      // 易伤孢子冷却

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit BugSporeRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(lastVulnerableTurn), static_cast<int>(lastFrailTurn), static_cast<int>(lastWasSmash)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 3 || state[0] < -99 || state[0] > 1000000 || state[1] < -99 || state[1] > 1000000 || state[2] < 0 || state[2] > 1) return false;
        lastVulnerableTurn = static_cast<int>(state[0]);
        lastFrailTurn = static_cast<int>(state[1]);
        lastWasSmash = static_cast<bool>(state[2]);
        return true;
    }

   // lastVulnerableTurn、lastFrailTurn、lastWasSmash 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    // 三个招式的编号，用来在「当前可用」的列表里挑一个。
    // 招式记录只在该怪物内部解释，限制作用域可避免其他敌人的同名动作被误用。
    enum class MoveEnum { VULNERABLE_SPORES, FRAIL_SPORES, SMASH };

    // 出招，并顺手记下冷却所需的回合数。
    void useMove(MoveEnum move, int turn);

    // 初值 -99：保证第 2 回合两个孢子就已经过了冷却、可以直接用。
    int lastVulnerableTurn = -99;
    int lastFrailTurn = -99;
    bool lastWasSmash = false;  // 猛砸不能连着用
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BUG_SPORE_ROLE_H
