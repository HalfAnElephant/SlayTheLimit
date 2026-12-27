// Classes/core/roles/enemies/prompt_gateway/GatekeeperRole.h
// 1004 入口守门员。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1004 入口守门员（The Gatekeeper）：请求入口的章节 Boss。
 *
 *  额度 150，两个阶段，切换点由自己的额度决定：
 *
 *    阶段一  昏眩 1 → 攻击 10 → 攻击 10
 *    阶段二  12 伤 + 缠结 1 → 6×2 → 6×2
 *
 *  额度掉到一半以下时当场转阶段：意图立刻变成「眩晕」，
 *  下一次出招由回合开始时的 rollIntent 重新决定。
 */
class GatekeeperRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 150;

    // 阶段一：攻击 10。
    static constexpr int ATTACK = 10;

    // 阶段二：12 伤 + 缠结 1。
    static constexpr int ENTANGLE_ATTACK = 12;
    static constexpr int ENTANGLE_STACKS = 1;

    // 阶段二：6×2。
    static constexpr int MULTI_DAMAGE = 6;
    static constexpr int MULTI_HITS = 2;

    explicit GatekeeperRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换。
     *
     *  放在掉血的当场而不是回合开始，玩家打进阶段的那张牌结算完
     *  就能看到意图变成「眩晕」。
     */
    void onHealthLost() override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    int getPhase() const { return phase; }

    std::string describeMechanic() const override;

   private:
    int phase = 1;
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_GATEKEEPER_ROLE_H
