// Classes/core/roles/enemies/prompt_gateway/QuantizationBeetleRole.h
// 1131 量化甲虫。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_QUANTIZATION_BEETLE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_QUANTIZATION_BEETLE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 第一回合施加缩小，之后轮换两种攻击。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1131 量化甲虫（Quantization Beetle）。
 *
 *  开场先废掉你的输出，再开始打：
 *    第 1 回合  缩小    给全体玩家上「缩小」（攻击伤害 -30%）
 *    之后       大啃 7 ↔ 践踏 13 交替
 *
 *  「缩小」不叠加、也不按回合数衰减，它挂在施加者身上——
 *  这只甲虫一死，缩小立刻解除。所以真正的解法是尽快把它打死，
 *  而不是硬扛着 30% 的减伤慢慢磨。
 */
class QuantizationBeetleRole final : public Enemy {
   public:
    // 额度区间 38-40，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 38;
    static constexpr int MAX_MAX_HEALTH = 40;
    static constexpr int CHOMP_DAMAGE = 7;  // 大啃
    static constexpr int STOMP_DAMAGE = 13; // 践踏
    static constexpr int SHRINK_STACKS = 1; // 缩小不叠加，1 层就够

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit QuantizationBeetleRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_QUANTIZATION_BEETLE_ROLE_H
