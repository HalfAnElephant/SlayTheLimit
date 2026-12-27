// Classes/core/roles/enemies/prompt_gateway/KinPriestRole.h
// 1002 同族神官。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_PRIEST_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_PRIEST_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 不同拍的攻击分别施加易伤、虚弱或进行多段打击。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1002 同族神官（Kin Priest）。
 *
 *  「同源集群」遭遇的主位。它是这场 Boss 战的唯一胜利条件：
 *  两个同族信徒是爪牙，只要神官倒下，战斗立刻结束，信徒还剩多少血都不管。
 *  所以玩家实际上是在「先清信徒减压」和「顶着信徒强杀神官」之间做取舍。
 *
 *  招式是四回合循环：
 *    1. 脆弱法球  8 伤害 + 1 层脆弱
 *    2. 虚弱法球  8 伤害 + 1 层虚弱
 *    3. 灵魂光束  3×3 伤害
 *    4. 黑暗仪式  +2 力量
 *
 *  第 1、2 回合的两种法球是这场战斗的主要压力来源：
 *  脆弱让玩家的格挡变薄，虚弱让玩家的输出变低，
 *  正好卡在「想强杀神官」和「想先清信徒」这两条路的中间。
 */
class KinPriestRole final : public Enemy {
   public:
    // Boss 血量固定，不掷点：同一场 Boss 战可以复现。
    static constexpr int MAX_HEALTH = 190;

    static constexpr int ORB_DAMAGE = 8;          // 脆弱法球 / 虚弱法球
    static constexpr int ORB_DEBUFF_STACKS = 1;   // 法球附带的负面层数
    static constexpr int SOUL_BEAM_DAMAGE = 3;    // 灵魂光束每段
    static constexpr int SOUL_BEAM_HITS = 3;      // 灵魂光束段数（共 9）
    static constexpr int RITUAL_STRENGTH = 2;     // 黑暗仪式给的力量

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit KinPriestRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_PRIEST_ROLE_H
