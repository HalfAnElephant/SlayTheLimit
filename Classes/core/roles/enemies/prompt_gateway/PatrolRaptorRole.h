// Classes/core/roles/enemies/prompt_gateway/PatrolRaptorRole.h
// 1012 巡检猛禽。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PATROL_RAPTOR_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PATROL_RAPTOR_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 俯冲与连续啄击按回合交替，出手次数是策略的一部分。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1012 巡检猛禽（Patrol Raptor）。
 *
 *  在自己那片林子上空来回巡视，越打越凶：
 *    飞扑 17 ↔ 啄击 3×3 交替
 *    领地意识：自己回合结束时 +1 力量，永久累加
 *
 *  力量是每回合白涨的，所以这是一只「拖不得」的精英：
 *  第 1 回合飞扑 17，到第 5 回合已经涨到 21，啄击也从 9 涨到 21。
 *
 *  注意「领地意识」不是写在这只怪里的逻辑，而是一条普通 buff——
 *  它挂在 BuffTypeEnum::TERRITORIAL 上，由 takeTurn 在回合末统一触发。
 *  以后别的怪要同样的效果，出生时 addBuff 一下就够了。
 */
class PatrolRaptorRole final : public Enemy {
   public:
    // 额度区间 81-84，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 81;
    static constexpr int MAX_MAX_HEALTH = 84;
    static constexpr int SWOOP_DAMAGE = 17;       // 飞扑
    static constexpr int PECK_DAMAGE = 3;         // 啄击单段伤害
    static constexpr int PECK_HITS = 3;           // 啄击段数
    static constexpr int TERRITORIAL_STACKS = 1;  // 领地意识层数

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit PatrolRaptorRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PATROL_RAPTOR_ROLE_H
