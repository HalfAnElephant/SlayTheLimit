// Classes/core/roles/enemies/prompt_gateway/ScraperAxeRole.h
// 1231 抓取斧手。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_AXE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_AXE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 小挥击兼顾格挡，大挥击只输出伤害。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1231 抓取斧手（Scraper Axe）：劫掠者团伙里最中庸的一只。
 *
 *  两招交替，攻守各占一半：
 *    挥击      5 点伤害 + 自己 5 点格挡
 *    大力挥舞  12 点伤害
 *
 *  「挥击」是唯一一个「打一下顺便架住」的招式，所以用 attackAndBlock
 *  合成一个意图，而不是拆成「攻击」+「格挡」两个——拆开的话意图栏
 *  会显示成两件事，玩家看不出这一下其实只花一个回合。
 */
class ScraperAxeRole final : public Enemy {
   public:
    // 额度区间 20-22，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 20;
    static constexpr int MAX_MAX_HEALTH = 22;
    static constexpr int SWING_DAMAGE = 5;      // 挥击伤害
    static constexpr int SWING_BLOCK = 5;       // 挥击附带的格挡
    static constexpr int BIG_SWING_DAMAGE = 12;  // 大力挥舞

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ScraperAxeRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_AXE_ROLE_H
