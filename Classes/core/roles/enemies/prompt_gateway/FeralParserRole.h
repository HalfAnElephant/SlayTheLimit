// Classes/core/roles/enemies/prompt_gateway/FeralParserRole.h
// 1181 原始解析兽。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_FERAL_PARSER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_FERAL_PARSER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 上次招式影响下一次可选动作，历史需要跟随各自的敌人实例。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1181 原始解析兽（Feral Parser）：密林困难池里的单只硬怪。
 *
 *  血量固定 72，招式朴素但每一下都很疼：
 *    爪击      4×2 伤害（共 8）
 *    狂乱撕扯  14 伤害
 *    怒吼      给玩家 3 层易伤
 *
 *  循环规则：
 *    第 1 回合必定「爪击」；
 *    之后在剩下的招里等概率抽，且不允许和上一手重复（冷却 1）；
 *    「怒吼」整场只能用 1 次，用掉后退出候选池。
 *
 *  怒吼用掉以后只剩两招，随机就退化成「爪击 ↔ 狂乱撕扯」的严格交替——
 *  这是规则的自然结果，不需要额外写分支。
 *
 *  为什么 4×2 要拆成两段：每段单独结算格挡与易伤。
 *  玩家有 5 点格挡时，一次 8 点只掉 3 血；拆成两段则先挡 4、再挡 1，
 *  总掉血更少，但格挡消耗的节奏不同，手感更接近原版。
 */
class FeralParserRole final : public Enemy {
   public:
    // 血量固定 72，没有区间。工厂仍然走 rollInRange，上下界相同即可。
    static constexpr int MIN_MAX_HEALTH = 72;
    static constexpr int MAX_MAX_HEALTH = 72;
    static constexpr int CLAW_DAMAGE = 4;      // 爪击单段伤害
    static constexpr int CLAW_HITS = 2;        // 爪击段数
    static constexpr int RIP_DAMAGE = 14;      // 狂乱撕扯
    static constexpr int ROAR_VULNERABLE = 3;  // 怒吼给的易伤层数

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit FeralParserRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(lastMove), static_cast<int>(roarUsed)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 2 || state[0] < 0 || state[0] > 2 || state[1] < 0 || state[1] > 1) return false;
        lastMove = static_cast<MoveEnum>(state[0]);
        roarUsed = static_cast<bool>(state[1]);
        return true;
    }

   // lastMove、roarUsed 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    // 三招的身份。用枚举而不是 0/1/2，因为「上一手是谁」要拿去和候选池比较，
    // 纯数字读起来没有意义。
    // 招式记录只在该怪物内部解释，限制作用域可避免其他敌人的同名动作被误用。
    enum class MoveEnum { CLAW, RIP, ROAR };

    MoveEnum lastMove = MoveEnum::CLAW;  // 上一手出的是什么
    bool roarUsed = false;               // 怒吼整场只能用一次
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_FERAL_PARSER_ROLE_H
