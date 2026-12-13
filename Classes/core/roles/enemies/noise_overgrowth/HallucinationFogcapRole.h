// Classes/core/roles/enemies/noise_overgrowth/HallucinationFogcapRole.h
// 1171 幻觉菌主。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_HALLUCINATION_FOGCAP_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_HALLUCINATION_FOGCAP_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1171 幻觉菌主（Hallucination Fogcap）。
 *
 *  第 1 回合先召唤一只幻觉之眼，之后在「重击 / 头槌」之间按概率分支：
 *    1. 非重击之后  → 必用重击；
 *    2. 重击之后    → 40% 再重击、60% 头槌；
 *    3. 连续两次重击后 → 必为头槌；
 *    4. 头槌之后    → 必接重击。
 *
 *  规则 1 和 4 是同一件事（头槌后必接重击），所以实现里只留一个判断：
 *  「上一次不是重击 → 这次必是重击」。
 *
 *  重击会给自己叠力量，所以拖得越久它打得越疼；头槌是纯伤害，
 *  但 14 点在没有格挡时也很致命。玩家实际上是在赌它这一回合掷到哪个。
 */
class HallucinationFogcapRole final : public Enemy {
   public:
    // 血量固定，不掷点：同一场战斗可以复现。
    static constexpr int MAX_HEALTH = 74;

    static constexpr int HEAVY_HIT_DAMAGE = 8;      // 重击伤害
    static constexpr int HEAVY_HIT_STRENGTH = 1;    // 重击附带的力量
    static constexpr int HEADBUTT_DAMAGE = 14;      // 头槌伤害

    // 重击之后「再重击」的百分比。其余概率走头槌。
    static constexpr int HEAVY_HIT_CHANCE = 40;

    // 连续重击达到这个次数后，下一手强制头槌。
    static constexpr int HEAVY_STREAK_LIMIT = 2;

    explicit HallucinationFogcapRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(hasSummoned), static_cast<int>(heavyStreak), static_cast<int>(lastWasHeavy)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 3 || state[0] < 0 || state[0] > 1 || state[1] < 0 || state[1] > 2 || state[2] < 0 || state[2] > 1) return false;
        hasSummoned = static_cast<bool>(state[0]);
        heavyStreak = static_cast<int>(state[1]);
        lastWasHeavy = static_cast<bool>(state[2]);
        return true;
    }

   private:
    bool hasSummoned = false;    // 虚幻孢子是否已经用过
    int heavyStreak = 0;         // 当前连续重击次数
    bool lastWasHeavy = false;   // 上一次用的是不是重击
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_HALLUCINATION_FOGCAP_ROLE_H
