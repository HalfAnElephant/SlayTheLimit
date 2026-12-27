// Classes/core/roles/enemies/prompt_gateway/ParasiteProcessRole.h
// 1013 寄生进程。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PARASITE_PROCESS_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PARASITE_PROCESS_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 生前交替感染和多段攻击，阵亡后还要生成新敌人。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1013 寄生进程（Parasite Process）。
 *
 *  噪声密林里一段会寄生的旧进程。额度 61–64，是精英里最薄的一只，
 *  但它的代价不在自己身上，而在玩家的牌堆里。
 *
 *  招式只有两拍，感染 ↔ 甩动 交替：
 *
 *    感染  往弃牌堆塞 3 张「感染」。那张牌 0 费、打不出去，
 *          回合结束还留在手上就掉 3 点额度——拖得越久越难受。
 *    甩动  4 段各 4 点。格挡要分段吃，所以是 attackMulti。
 *
 *  特性「寄生物」：它死透了，体内那条蠕虫才爬出来。
 *  蠕虫进程自带「出场眩晕」，所以冒出来那回合不会咬人。
 *
 *  这也是它不能做成爪牙的原因：爪牙不计入清场判定，
 *  一杀死寄生进程就会被判定胜利，亡语根本没机会结算。
 */
class ParasiteProcessRole final : public Enemy {
   public:
    // 额度掷点区间。精英战允许一点浮动，但不像小怪那样拉开太宽。
    static constexpr int MIN_MAX_HEALTH = 61;
    static constexpr int MAX_MAX_HEALTH = 64;

    // 感染：洗入 3 张「感染」。
    static constexpr int INFECT_CARDS = 3;

    // 甩动：4 段各 4 点。
    static constexpr int FLING_DAMAGE = 4;
    static constexpr int FLING_HITS = 4;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit ParasiteProcessRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_PARASITE_PROCESS_ROLE_H
