// Classes/core/roles/enemies/prompt_gateway/WrigglerProcessRole.h
// 1241 蠕虫进程。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_WRIGGLER_PROCESS_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_WRIGGLER_PROCESS_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 被召唤时有初始眩晕，后续咬击和扭动由回合与站位共同决定。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1241 蠕虫进程（Wriggler Process）。
 *
 *  密林里最不值钱的一种东西：一段还在跑的、没人调用的进程。
 *  血量只有 17-21，但它有两个让人难受的地方。
 *
 *  一、按站位错开起手。
 *      1、3 号位先「污秽啃咬」，2、4 号位先「扭动」，之后每回合翻转。
 *      所以四只一起出场时，场上永远有两只在咬、两只在扭，
 *      玩家没办法靠「先杀哪只」把节奏统一掉。
 *
 *  二、扭动会往牌堆里塞「感染」。
 *      感染是不可打出的 0 费牌，留在手上过回合要掉 3 点额度。
 *      它逼着玩家要么花牌位把它弃掉，要么硬吃伤害。
 *      顺带这只怪自己还涨 2 点力量，所以拖得越久越疼。
 *
 *  三、被寄生进程召唤时登场即眩晕。
 *      这一条在构造函数里完成：setIntent(Intent::stun())。
 *      因为它只可能被召唤出场，所以不需要额外的「要不要眩晕」开关；
 *      真要把它放进遭遇表，startTurn 的 rollIntent 也会把这个意图覆盖掉。
 */
class WrigglerProcessRole final : public Enemy {
   public:
    // 额度区间 17-21，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 17;
    static constexpr int MAX_MAX_HEALTH = 21;

    static constexpr int NASTY_BITE_DAMAGE = 6;  // 污秽啃咬：单段
    static constexpr int WRIGGLE_INFECTION = 1;  // 扭动：洗入几张感染
    static constexpr int WRIGGLE_STRENGTH = 2;   // 扭动：涨几点力量

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit WrigglerProcessRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_WRIGGLER_PROCESS_ROLE_H
