// Classes/core/roles/enemies/compute_furnace/QuotaAuditorRole.h
// 3001 配额审计官。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 3001 配额审计官（Quota Auditor）：算力熔炉的章节 Boss。
 *
 *  额度 210，两个阶段：
 *
 *    阶段一  三拍循环里一次扣 1 算力，其余两次攻击 16。
 *    阶段二  攻击升到 19，并启动 7 次有效行动的倒计时；
 *            归零后下一回合预告「立即终止运行」。
 *
 *  玩家每回合打出 4 张或更多牌，它还会施加缠结。
 *  转阶段那次眩晕不消耗倒计时。
 */
class QuotaAuditorRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 210;

    // 阶段一 / 阶段二的攻击值。
    static constexpr int ATTACK_PHASE_ONE = 16;
    static constexpr int ATTACK_PHASE_TWO = 19;

    // 阶段二的倒计时：7 次有效行动后终止。
    static constexpr int AUDIT_TURNS = 7;

    // 玩家单回合出牌达到这个数就会被缠结。
    static constexpr int PUNISH_CARDS = 4;

    explicit QuotaAuditorRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换，并启动倒计时。 */
    void onHealthLost() override;

    /** @brief 行动后消耗倒计时，并检查玩家是否出牌过多。 */
    void takeTurn(BattleField& field) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    int getPhase() const { return phase; }

    std::string describeMechanic() const override;

   private:
    int phase = 1;
    int phaseTurn = 0;
    int countdown = -1;  // -1 表示没有倒计时
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_COMPUTE_FURNACE_QUOTA_AUDITOR_ROLE_H
