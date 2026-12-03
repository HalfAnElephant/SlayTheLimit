// Classes/core/roles/enemies/noise_overgrowth/TokenLeechRole.h
// 1201 Token 吸血虫。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_TOKEN_LEECH_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_TOKEN_LEECH_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1201 Token 吸血虫（Token Leech）：靠「紧缠」慢慢吸干你。
 *
 *  循环：「缠身 → 重击／甩动（随机）→ 缠身」，两回合一轮：
 *    缠身   给玩家 3 层「紧缠」
 *    重击   7 伤害 + 自己 5 点缓存（缓存 = 格挡）
 *    甩动   12 伤害
 *
 *  威胁全在「紧缠」上：每回合结束按层数掉血，无视格挡，而且层数会累加。
 *  缠身是奇数回合固定放的，所以拖到第 6 回合时玩家每回合已经在掉 9 点血，
 *  这时再叠上重击的 7 点和甩动的 12 点，格挡完全不够用。
 *
 *  对策是优先杀它——紧缠绑定施加者，它一死，这条状态立刻失效
 *  （见 BuffInfo::linkedToSource 与 BaseRole::tickBuffs 的 isOrphaned 判断）。
 *
 *  血量 53–55，是本层普通怪里最厚的一档，和它「拖不起」的设计是配套的。
 */
class TokenLeechRole final : public Enemy {
   public:
    // 额度区间 53-55。
    static constexpr int MIN_MAX_HEALTH = 53;
    static constexpr int MAX_MAX_HEALTH = 55;
    static constexpr int COIL_CONSTRICT = 3;   // 缠身：给玩家几层紧缠
    static constexpr int SMASH_DAMAGE = 7;     // 重击伤害
    static constexpr int SMASH_BLOCK = 5;      // 重击附带的缓存
    static constexpr int THRASH_DAMAGE = 12;   // 甩动

    explicit TokenLeechRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_TOKEN_LEECH_ROLE_H
