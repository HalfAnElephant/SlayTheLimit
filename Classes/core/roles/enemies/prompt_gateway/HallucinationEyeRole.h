// Classes/core/roles/enemies/prompt_gateway/HallucinationEyeRole.h
// 1172 幻觉之眼。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_HALLUCINATION_EYE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_HALLUCINATION_EYE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 本体的作用是塞入干扰牌，敌方行动也可以完全没有直接伤害。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1172 幻觉之眼（Hallucination Eye）。
 *
 *  幻觉菌主召唤出来的爪牙，本身不单独构成遭遇。
 *
 *  两个特性决定了它的定位：
 *    - 爪牙：打死它不算赢，菌主倒下战斗才结束；
 *    - 幻象：它被打死后下一个回合满血复活，所以「清掉它」这件事
 *      只能换来一个回合的喘息，不是永久解决。
 *
 *  招式只有「牵制」：每回合往玩家弃牌堆洗入 3 张「晕眩」。
 *  晕眩是不可打出、回合结束自动消耗的状态牌，作用是挤占手牌位——
 *  拖着不打菌主，手牌就会被晕眩越填越满。
 */
class HallucinationEyeRole final : public Enemy {
   public:
    // 血量固定，不掷点。
    static constexpr int MAX_HEALTH = 6;

    // 每次「牵制」洗入的晕眩张数。
    static constexpr int DIZZY_CARDS = 3;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit HallucinationEyeRole(int maxHealth = MAX_HEALTH);

    // 爪牙：不构成胜利条件。
    bool isMinion() const override { return true; }

    // 幻象：死亡后下一个回合满血复活。
    bool revivesOnDeath() const override { return true; }

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_HALLUCINATION_EYE_ROLE_H
