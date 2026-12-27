// Classes/core/roles/enemies/prompt_gateway/LogSlimeSmallRole.h
// 1123 日志黏体·小。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_SMALL_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_SMALL_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 固定使用冲撞，仍需接受战场统一的选招和行动调度。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1123 日志黏体·小（Log Slime S）。
 *
 *  全场最单纯的一只：每回合都只会冲撞，4 点伤害。
 *  额度也只有 7-11，属于「打掉就完事」的填充怪。
 */
class LogSlimeSmallRole final : public Enemy {
   public:
    // 额度区间 7-11，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 7;
    static constexpr int MAX_MAX_HEALTH = 11;
    static constexpr int TACKLE_DAMAGE = 4;  // 冲撞

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit LogSlimeSmallRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LOG_SLIME_SMALL_ROLE_H
