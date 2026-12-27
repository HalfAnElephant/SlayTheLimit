// Classes/core/roles/enemies/prompt_gateway/ScraperAssassinRole.h
// 1232 抓取刺客。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_ASSASSIN_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_ASSASSIN_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 固定选择狙击，角色差异集中在攻击配置，仍与其他敌人共享行动入口。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1232 抓取刺客（Scraper Assassin）：只会一招，但一招就够疼。
 *
 *  每回合都是「致命射击」10 点伤害，没有任何变化。
 *
 *  这是整层唯一一只「意图永远不变」的怪。写成一个类看起来有点浪费，
 *  但它的价值在数值：18-23 血配每回合 10 点输出，玩家必须优先处理，
 *  否则三回合就被打穿。把它和斧手放在同一个编队里，取舍才有意义。
 */
class ScraperAssassinRole final : public Enemy {
   public:
    // 额度区间 18-23。
    static constexpr int MIN_MAX_HEALTH = 18;
    static constexpr int MAX_MAX_HEALTH = 23;
    static constexpr int KILLSHOT_DAMAGE = 10;  // 致命射击

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ScraperAssassinRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_ASSASSIN_ROLE_H
