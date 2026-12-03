// Classes/core/roles/enemies/noise_overgrowth/InkPhantomRole.h
// 1003 墨影幻灵。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_INK_PHANTOM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_INK_PHANTOM_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1003 墨影幻灵（Ink Phantom）。
 *
 *  噪声密林的 Boss。它不像精英那样每回合变强，而是靠一个四回合的固定循环
 *  把「小伤害 → 多段 → 大伤害 + 污染 → 蓄力」四件事排成一圈：
 *
 *    墨迹 7 → 墨水长枪 6×2 → 肢解 26 + 3 张伤口 → 准备 +2 力量
 *
 *  所以玩家的节奏是「挨小招 → 挨多段 → 扛大招 → 趁蓄力回合输出」。
 *  准备回合只涨力量不打人，是整轮里唯一的空档。
 *
 *  自带「滑溜 8」：前 8 次失去生命时只扣 1 点。这让多段攻击对它特别吃亏——
 *  墨水长枪 6×2 反过来打它自己时，两段会各吃掉一层滑溜。
 *  这是原版行为，applySlippery 里「用一次减一层」就是这个意思。
 *
 *  肢解塞进去的「伤口」是不可打出的 0 费牌，只能靠弃牌甩掉，
 *  所以这一招的真实代价不是 26 点血，而是接下来几个回合的手牌位。
 */
class InkPhantomRole final : public Enemy {
   public:
    // Boss 血量固定 173，不掷点：Boss 战的血量曲线要可复现。
    static constexpr int MAX_HEALTH = 173;
    static constexpr int SLIPPERY_STACKS = 8;  // 开局自带的滑溜层数

    static constexpr int INK_BLOT_DAMAGE = 7;       // 墨迹：单段
    static constexpr int LANCE_DAMAGE = 6;          // 墨水长枪：每段伤害
    static constexpr int LANCE_HITS = 2;            // 墨水长枪：段数
    static constexpr int DISMEMBER_DAMAGE = 26;     // 肢解：单段
    static constexpr int DISMEMBER_WOUNDS = 3;      // 肢解：洗入几张伤口
    static constexpr int PREPARE_STRENGTH = 2;      // 准备：涨几点力量

    explicit InkPhantomRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_INK_PHANTOM_ROLE_H
