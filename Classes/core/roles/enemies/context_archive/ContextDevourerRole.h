// Classes/core/roles/enemies/context_archive/ContextDevourerRole.h
// 2111 上下文吞噬者。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 2111 上下文吞噬者（Context Devourer）：上下文档案库的普通敌人。
 *
 *  三拍循环：把抽牌堆顶 2 张移入弃牌堆 → 攻击 11 → 攻击 11。
 *  它吃的是抽牌堆，不是手牌；弃掉的牌之后还会被抽回来。
 */
class ContextDevourerRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 52;
    static constexpr int ATTACK = 11;
    static constexpr int DISCARD_TOP = 2;

    explicit ContextDevourerRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_CONTEXT_DEVOURER_ROLE_H
