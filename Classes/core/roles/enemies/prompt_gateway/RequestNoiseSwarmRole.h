// Classes/core/roles/enemies/prompt_gateway/RequestNoiseSwarmRole.h
// 1151 请求噪声团。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_REQUEST_NOISE_SWARM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_REQUEST_NOISE_SWARM_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 首回合由站位分配招式，后续由每只噪声团自己的标记决定。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1151 请求噪声团（Request Noise Swarm）。
 *
 *  一个对象代表**一只**请求噪声团，遭遇时同时出场 3 只。
 *
 *  招式：
 *    刺击 Jab          3 伤害
 *    旋风 Whirlwind    2×3 伤害
 *    锐利凝视 Gaze     10 伤害
 *
 *  循环：首回合按站位起手——中间（slot 1）用旋风，两侧用刺击；
 *  之后「刺击」和「大动作」交替，大动作在锐利凝视/旋风里随机。
 *
 *  特性：自带滑溜 1，第一次被打时只掉 1 点血。所以打它们不要指望
 *  第一下就削掉血量，得先用小伤害把滑溜骗掉。
 */
class RequestNoiseSwarmRole final : public Enemy {
   public:
    // 额度区间 11-17，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 11;
    static constexpr int MAX_MAX_HEALTH = 17;
    static constexpr int JAB_DAMAGE = 3;          // 刺击
    static constexpr int WHIRLWIND_DAMAGE = 2;    // 旋风每段
    static constexpr int WHIRLWIND_HITS = 3;      // 旋风段数
    static constexpr int GAZE_DAMAGE = 10;        // 锐利凝视
    static constexpr int SLIPPERY_STACKS = 1;     // 自带的滑溜层数

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit RequestNoiseSwarmRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(nextIsBig)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 1 || state[0] < 0 || state[0] > 1) return false;
        nextIsBig = static_cast<bool>(state[0]);
        return true;
    }

   // nextIsBig 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    // 大动作：锐利凝视 / 旋风 等概率二选一。
    void useBigMove(BattleField& field);

    // 下一手是不是大动作。首回合按站位决定初值，
    // 之后每回合翻转，形成「刺击 ↔ 大动作」的交替。
    bool nextIsBig = false;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_REQUEST_NOISE_SWARM_ROLE_H
