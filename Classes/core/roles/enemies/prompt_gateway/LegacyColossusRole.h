// Classes/core/roles/enemies/prompt_gateway/LegacyColossusRole.h
// 1011 遗留巨像。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LEGACY_COLOSSUS_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LEGACY_COLOSSUS_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 沉睡、苏醒和持续攻击分属不同阶段，开场两个动作只出现一次。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1011 遗留巨像（Legacy Colossus）。
 *
 *  一段没人回收的旧进程，体量巨大、启动缓慢。
 *  额度 127，是第一章里最厚的一堵墙。
 *
 *  它的战斗分成很清楚的三个阶段：
 *
 *    第 1 回合  沉睡 —— 整回合不动，玩家可以放心铺场
 *    第 2 回合  苏醒 —— 一口气涨 10 点力量
 *    第 3 回合起 斩击 —— 13 点基础伤害，实际打出来是 23
 *
 *  设计稿里它还有一条常驻特性「缓慢」：
 *  本回合玩家每打出一张牌，它受到的攻击伤害 +10%。
 *  这条规则由本类自己实现（重写 modifyIncomingDamage 做乘算），
 *  同时用 BuffTypeEnum::SLOW 记账，让状态栏能统一显示。
 */
class LegacyColossusRole final : public Enemy {
   public:
    // 额度是固定值，不掷点：设计稿写死 127。
    static constexpr int MAX_HEALTH = 127;

    // 斩击：基础 13 点。力量由 modifyOutgoingDamage 另外加上去。
    static constexpr int SLASH_DAMAGE = 13;

    // 苏醒：一次性涨 10 点力量，之后每一刀都带着它。
    static constexpr int AWAKEN_STRENGTH = 10;

    // 缓慢：玩家每打出一张牌，受到的攻击伤害 +10%。
    // 缓慢的层数直接就是百分点（打一张叠 10 层 = +10%），
    // 所以这个常量同时是「每张牌加多少层」和「每层值多少百分比」。
    static constexpr int SLOW_PERCENT_PER_CARD = 10;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit LegacyColossusRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 守方修正：先走基类的易伤，再乘缓慢。
     *
     *  两者是相乘关系：易伤 1.5 × 缓慢 1.2 = 1.8，不是相加的 1.7。
     *  这条规则只属于遗留巨像，所以写在这里，不污染 BaseRole。
     */
    int modifyIncomingDamage(int amount) const override;

    /** @brief 玩家打出一张牌：缓慢叠一层（10 层 = +10%）。 */
    void onCardPlayed() override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_LEGACY_COLOSSUS_ROLE_H
