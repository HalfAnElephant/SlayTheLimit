// Classes/core/Enemy.h
// 敌方单位：在 BaseRole 之上增加意图和每回合行动。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ENEMY_H
#define SLAY_THE_LIMIT_CORE_ENEMY_H

#include <string>
#include <vector>

#include "core/roles/BaseRole.h"

/** @brief 战场：一次战斗中所有参战单位。下标即站位，0 表示最左。 */
struct BattleField {
    std::vector<BasePlayerRole*> players;  // 全体玩家：下标即站位
    std::vector<Enemy*> enemies;           // 全体敌人：下标即站位
    int turn = 1;                          // 当前第几回合：从 1 开始
};

/** @brief 敌人这一回合要做的事。所有意图都收在这一个类里。 */
class Intent {
   public:
    /** @brief 意图种类。加新意图时在这里加一项。 */
    enum class IntentTypeEnum {
        NONE,    // 还没决定
        ATTACK,  // 攻击：对全体玩家，不选目标
        DEFEND,  // 格挡：给指定站位的敌人
    };

    Intent() = default;  // 默认 NONE，表示“还没决定”

    // ---- 造意图：敌人按需调用 ----
    static Intent attack(int damage);           // 攻击全体玩家
    static Intent defend(int block, int slot);  // 给 slot 号位的敌人加格挡

    // ---- 查询 ----
    IntentTypeEnum getKind() const { return kind; }
    bool isNone() const { return kind == IntentTypeEnum::NONE; }
    int getValue() const { return value; }  // 伤害值或格挡值
    int getSlot() const { return slot; }    // 格挡目标站位，攻击时无意义
    std::string describe() const;           // 日志用，如“攻击 5 点”

    // ---- 执行：只负责“做”，不负责“记账” ----
    void execute(Enemy& self, BattleField& field) const;

   private:
    Intent(IntentTypeEnum kind, int value, int slot);

    IntentTypeEnum kind = IntentTypeEnum::NONE;  // 意图种类：默认还没决定
    int value = 0;                               // 数值：攻击伤害或格挡点数
    int slot = 0;                                // 格挡目标站位：只有 DEFEND 用
};

/** @brief 敌方单位：在 BaseRole 之上增加“意图”和每回合的行动。
 *
 *  站位不在对象里存，统一由 BattleField 的下标表达，避免两份真相。
 */
class Enemy : public BaseRole {
   public:
    // 所有敌人都是敌人，派生类不用再各自重写一遍。
    bool isEnemy() const override { return true; }

    // 让基类指针能认出“我是敌人”，对应 BasePlayerRole 的 asPlayer()。
    Enemy* asEnemy() override { return this; }

    // 本回合意图，永远是有效对象；isNone() 表示还没决定。
    const Intent& getCurrentIntent() const { return intent; }

    // 回合开始时由战斗流程调用，turn 是本场第几回合（从 1 开始）。
    // 每个敌人按回合数决定自己出什么意图。
    virtual void rollIntent(int turn) = 0;

    // 执行当前意图。
    virtual void takeTurn(BattleField& field);

   protected:
    Enemy(RoleIdEnum id, std::string name, int maxHealth);

    // 派生类在 rollIntent() 里用它公布意图。
    void setIntent(Intent next) { intent = next; }

   private:
    Intent intent;  // 本回合意图：默认 NONE
};

#endif  // SLAY_THE_LIMIT_CORE_ENEMY_H
