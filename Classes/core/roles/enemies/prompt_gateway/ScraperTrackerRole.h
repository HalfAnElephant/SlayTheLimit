// Classes/core/roles/enemies/prompt_gateway/ScraperTrackerRole.h
// 1235 抓取追踪手。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_TRACKER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_TRACKER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 先对玩家施加脆弱，后续进入攻击流程。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1235 抓取追踪手（Scraper Tracker）：开局先削弱，之后一直咬。
 *
 *  循环：
 *    第 1 回合  追踪：给玩家 2 层脆弱（格挡 -25%）
 *    第 2 回合起 每回合「放狗」8 点伤害
 *
 *  只有第一回合和后面不一样，所以不需要记状态，看 field.turn 就够了。
 *
 *  它自己不疼，疼在把玩家的格挡削掉 25%——同一编队里如果有弩手，
 *  「装填 + 射击」的那一发会明显更难挡。所以它的威胁取决于队友，
 *  这也是劫掠者团伙按 3 只随机组合出场时最需要留意的搭配。
 */
class ScraperTrackerRole final : public Enemy {
   public:
    // 额度区间 21-25。
    static constexpr int MIN_MAX_HEALTH = 21;
    static constexpr int MAX_MAX_HEALTH = 25;
    static constexpr int TRACK_FRAIL = 2;        // 追踪给的脆弱层数
    static constexpr int UNLEASH_DAMAGE = 8;     // 放狗

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ScraperTrackerRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_TRACKER_ROLE_H
