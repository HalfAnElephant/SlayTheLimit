// Classes/core/roles/enemies/prompt_gateway/BitNibblerRole.h
// 1111 比特啃咬虫。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BIT_NIBBLER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BIT_NIBBLER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 同种敌人通过数量与站位错开起手，之后共享三招循环。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1111 比特啃咬虫（Bit Nibbler）：噪声密林最基础的杂兵。
 *
 *  三招闭环，靠「打 → 打+架 → 蓄力」的节奏磨人：
 *    顶撞     12 点伤害
 *    犹豫斩击  6 点伤害 + 自己 5 点格挡
 *    哈气     自己 +2 力量
 *
 *  起手位置随出场数量变化：
 *    单只：顶撞 → 犹豫斩击 → 哈气 → 顶撞 ...
 *    两只：1 号位从「犹豫斩击」起手，2 号位从「哈气」起手，
 *          之后各自按同样顺序闭环。
 *  这样两只一起出现时，第一回合不会同时砸两个 12 点，玩家有喘息空间。
 */
class BitNibblerRole final : public Enemy {
   public:
    // 额度区间 42-46，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 42;
    static constexpr int MAX_MAX_HEALTH = 46;
    static constexpr int BUTT_DAMAGE = 12;   // 顶撞
    static constexpr int SLICE_DAMAGE = 6;   // 犹豫斩击
    static constexpr int SLICE_BLOCK = 5;    // 犹豫斩击附带的格挡
    static constexpr int HISS_STRENGTH = 2;  // 哈气给的力量

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit BitNibblerRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

   // 招式循环长度只影响内部算法。private 限制外部依赖，static constexpr 让所有实例共享编译期常量。
   private:
    static constexpr int MOVE_COUNT = 3;  // 三招一循环
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_BIT_NIBBLER_ROLE_H
