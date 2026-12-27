// Classes/core/roles/enemies/prompt_gateway/ThrottleVineRole.h
// 1211 限流藤蔓。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_VINE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_VINE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 多段挥击、附带限制的抓取和普通攻击形成三拍循环。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1211 限流藤蔓（Throttle Vine）：用「缠结」拖慢你的出牌节奏。
 *
 *  三招死循环：挥击 → 紧绕藤蔓 → 大啃。
 *    挥击     6×2 伤害（共 12）
 *    紧绕藤蔓 8 伤害 + 1 层缠结
 *    大啃     16 伤害
 *
 *  它的威胁不在伤害，而在「缠结」：攻击牌 +1 费，持续一回合。
 *  每三回合给一次，等于每三回合就有一个回合打不出原本的费用曲线——
 *  手牌里攻击牌多的时候，这个回合基本只能打一张。
 *
 *  对策是留一张防御牌或者攒够能量过牌，别让缠结那一回合卡住整套连招。
 *
 *  血量 61，困难池单只出现。
 */
class ThrottleVineRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 61;

    static constexpr int SWIPE_DAMAGE = 6;    // 挥击每段伤害
    static constexpr int SWIPE_HITS = 2;      // 挥击段数（共 12）
    static constexpr int GRASP_DAMAGE = 8;    // 紧绕藤蔓伤害
    static constexpr int GRASP_ENTANGLE = 1;  // 紧绕藤蔓给的缠结层数
    static constexpr int CHOMP_DAMAGE = 16;   // 大啃

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ThrottleVineRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_THROTTLE_VINE_ROLE_H
