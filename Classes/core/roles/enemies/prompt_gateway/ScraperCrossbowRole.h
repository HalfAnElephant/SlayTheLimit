// Classes/core/roles/enemies/prompt_gateway/ScraperCrossbowRole.h
// 1234 抓取弩手。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_CROSSBOW_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_CROSSBOW_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 装填时按自身站位防守，射击时转向玩家。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1234 抓取弩手（Scraper Crossbow）：装填一回合，然后打一发大的。
 *
 *  两招交替：
 *    装填    3 点格挡
 *    射击！  14 点伤害
 *
 *  节奏非常清楚：奇数回合它在装填，玩家可以放心输出；
 *  偶数回合那 14 点砸下来，要么用格挡吃掉，要么硬吃。
 *
 *  「装填」的格挡是给自己加的，所以用 defend 意图并把自己的站位传进去——
 *  这是本组唯一需要用到 slot 参数的怪。
 */
class ScraperCrossbowRole final : public Enemy {
   public:
    // 额度区间 18-21。
    static constexpr int MIN_MAX_HEALTH = 18;
    static constexpr int MAX_MAX_HEALTH = 21;
    static constexpr int RELOAD_BLOCK = 3;   // 装填
    static constexpr int FIRE_DAMAGE = 14;   // 射击！

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ScraperCrossbowRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_CROSSBOW_ROLE_H
