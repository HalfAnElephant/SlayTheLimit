// Classes/core/roles/enemies/prompt_gateway/ComputeConstructRole.h
// 1221 算力构装体。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_CONSTRUCT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_CONSTRUCT_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 首回合独立蓄力，之后才进入固定循环。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1221 算力构装体（Compute Construct）：自带护甲和人工制品的坦克。
 *
 *  开局就带 13 点格挡和 1 层人工制品：
 *    格挡在第一次敌人阶段会被 clearBlock 清掉，正好覆盖玩家第一回合的输出；
 *    人工制品挡掉玩家第一次上的负面状态（易伤、虚弱、缩小都算）。
 *
 *  循环：
 *    第 1 回合    蓄能：自己 +2 力量
 *    第 2 回合起  重复轰击 → 重复轰击 → 排出，三回合一轮
 *
 *  力量每轮 +2，所以「重复轰击」的伤害是 7 → 9 → 11 …，
 *  而「排出」是 5×2 的两段攻击，同样吃力量加成。
 *  它没有爆发，但拖到第 6 回合以后每回合都是二十点起步。
 */
class ComputeConstructRole final : public Enemy {
   public:
    // 血量固定 65，没有区间。
    static constexpr int MIN_MAX_HEALTH = 65;
    static constexpr int MAX_MAX_HEALTH = 65;
    static constexpr int START_BLOCK = 13;     // 战斗开始自带的格挡
    static constexpr int START_ARTIFACT = 1;   // 自带的人工制品层数
    static constexpr int CHARGE_STRENGTH = 2;  // 蓄能给的力量
    static constexpr int BLAST_DAMAGE = 7;     // 重复轰击伤害
    static constexpr int BLAST_STRENGTH = 2;   // 重复轰击附带的力量
    static constexpr int EXPEL_DAMAGE = 5;     // 排出的单段伤害
    static constexpr int EXPEL_HITS = 2;       // 排出的段数

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ComputeConstructRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_COMPUTE_CONSTRUCT_ROLE_H
