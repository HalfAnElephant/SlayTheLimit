// Classes/core/roles/enemies/context_archive/SafetyReviewerRole.h
// 2131 安全审查员。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 2131 安全审查员（Safety Reviewer）：上下文档案库的普通敌人。
 *
 *  三拍循环：虚弱 2 → 攻击 10 + 缓存 7 → 攻击 10 + 缓存 7。
 *  它出手后会自己架起缓存，所以要先把那层缓存打掉再谈输出。
 */
class SafetyReviewerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 55;
    static constexpr int ATTACK = 10;
    static constexpr int BLOCK = 7;

    explicit SafetyReviewerRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_SAFETY_REVIEWER_ROLE_H
