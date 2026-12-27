// Classes/core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.h
// 1122 缓存黏体·中。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_MEDIUM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_MEDIUM_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 污染和攻击按回合交替，行动节奏由战场统一提供。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1122 缓存黏体·中（Cache Slime M）。
 *
 *  固定两招交替，节奏完全可预测：
 *    黏糊射击  往弃牌堆洗入 2 张「黏液」
 *    团块射击  8 点伤害
 *
 *  第 1 回合是黏糊射击，之后「黏糊射击 → 团块射击」交替。
 *  也就是说玩家有两回合的准备时间来处理塞进来的牌。
 */
class CacheSlimeMediumRole final : public Enemy {
   public:
    // 额度区间 32-35，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 32;
    static constexpr int MAX_MAX_HEALTH = 35;
    static constexpr int GOOP_CARDS = 2;    // 黏糊射击洗入张数
    static constexpr int CLUMP_DAMAGE = 8;  // 团块射击

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit CacheSlimeMediumRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_MEDIUM_ROLE_H
