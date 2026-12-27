// Classes/core/roles/enemies/context_archive/CuratorRole.h
// 2001 档案馆主。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 2001 档案馆主（The Curator）：上下文档案库的章节 Boss。
 *
 *  额度 210，两个阶段，切换点由自己的额度决定：
 *
 *    阶段一  抽牌堆污染 2 张伤口 → 封存 1 张 → 攻击 16
 *    阶段二  抽牌堆污染 3 张伤口 → 封存 2 张 → 复制上一张牌的基础效果
 *
 *  额度掉到一半以下时清掉自身的虚弱、易伤和中毒，然后进入阶段二。
 */
class CuratorRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 210;

    // 阶段一 / 阶段二的攻击值。
    static constexpr int ATTACK = 16;

    // 阶段一 / 阶段二各自污染抽牌堆的伤口张数。
    static constexpr int POLLUTE_PHASE_ONE = 2;
    static constexpr int POLLUTE_PHASE_TWO = 3;

    explicit CuratorRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    /** @brief 掉血当场判定阶段切换，并清掉身上的负面状态。 */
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

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CURATOR_ROLE_H
