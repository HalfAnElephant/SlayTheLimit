// Classes/core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.h
// 1191 算力果实。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_JAXFRUIT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_JAXFRUIT_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 每次攻击都伴随自身强化，招式虽然固定，后续伤害仍受累积力量影响。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1191 算力果实（Compute Jaxfruit）：只有一招，但每回合都在变强。
 *
 *  每回合都是「能量球」：3 点伤害 + 自己 2 点力量。
 *
 *  血量只有 31-33，看起来很好欺负，实际伤害曲线是
 *  3 → 5 → 7 → 9 → 11 → 13 …
 *  第 5 回合就翻了四倍。它和抓取刺客属于同一类设计意图——「必须优先处理」，
 *  区别在于刺客的压力来自基础值，它的压力来自成长。
 *
 *  正因为只有一招，这只怪反而最适合用来验证 attackAndBuff：
 *  如果意图写错了，伤害曲线会立刻变得不对，很容易看出来。
 */
class ComputeJaxfruitRole final : public Enemy {
   public:
    // 额度区间 31-33。
    static constexpr int MIN_MAX_HEALTH = 31;
    static constexpr int MAX_MAX_HEALTH = 33;
    static constexpr int ORB_DAMAGE = 3;      // 能量球伤害
    static constexpr int ORB_STRENGTH = 2;    // 能量球给自己的力量

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ComputeJaxfruitRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_JAXFRUIT_ROLE_H
