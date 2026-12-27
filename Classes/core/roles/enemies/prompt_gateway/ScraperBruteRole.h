// Classes/core/roles/enemies/prompt_gateway/ScraperBruteRole.h
// 1233 抓取暴徒。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_BRUTE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_BRUTE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 攻击与强化交替出现，强化面向自身。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1233 抓取暴徒（Scraper Brute）：越拖越疼的那种。
 *
 *  两招交替：
 *    殴打  7 点伤害
 *    怒吼  自己 +3 力量
 *
 *  力量是永久累加的，所以它的伤害曲线是 7 → 10 → 10 → 13 → 13 …
 *  和斧手不同，它没有格挡，是纯粹的「你不管我我就滚雪球」。
 *  血量 30-33 也是五只里最高的，拖到后面很难处理。
 */
class ScraperBruteRole final : public Enemy {
   public:
    // 额度区间 30-33。
    static constexpr int MIN_MAX_HEALTH = 30;
    static constexpr int MAX_MAX_HEALTH = 33;
    static constexpr int BEAT_DAMAGE = 7;        // 殴打
    static constexpr int ROAR_STRENGTH = 3;      // 怒吼给的力量

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ScraperBruteRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_SCRAPER_BRUTE_ROLE_H
