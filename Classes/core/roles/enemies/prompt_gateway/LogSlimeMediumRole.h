// Classes/core/roles/enemies/prompt_gateway/LogSlimeMediumRole.h
// 1124 日志黏体·中。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_MEDIUM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_MEDIUM_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 前两回合固定，之后要根据连续扑击次数限制出招。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1124 日志黏体·中（Log Slime M）。
 *
 *  起手是固定的，之后才开始随机：
 *    第 1 回合  黏糊射击（洗入 1 张「黏液」）
 *    第 2 回合  戳刺扑击（11 点伤害）
 *    之后       两招等概率二选一，但戳刺扑击最多连用 2 次
 *
 *  「最多连用 2 次」是这只怪唯一的记忆点：如果它连续两次扑击，
 *  第三次一定回到黏糊射击，玩家可以据此判断「下一手安全」。
 */
class LogSlimeMediumRole final : public Enemy {
   public:
    // 额度区间 26-28，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 26;
    static constexpr int MAX_MAX_HEALTH = 28;
    static constexpr int GOOP_CARDS = 1;      // 黏糊射击洗入张数
    static constexpr int POUNCE_DAMAGE = 11;  // 戳刺扑击

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit LogSlimeMediumRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(consecutivePounces)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 1 || state[0] < 0 || state[0] > 2) return false;
        consecutivePounces = static_cast<int>(state[0]);
        return true;
    }

   // consecutivePounces 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int consecutivePounces = 0;  // 戳刺扑击已经连用了几次
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_MEDIUM_ROLE_H
