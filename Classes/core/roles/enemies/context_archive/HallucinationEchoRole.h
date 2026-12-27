// Classes/core/roles/enemies/context_archive/HallucinationEchoRole.h
// 2121 幻觉回声。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_HALLUCINATION_ECHO_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_HALLUCINATION_ECHO_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 2121 幻觉回声（Hallucination Echo）：上下文档案库的普通敌人。
 *
 *  三拍循环：复制玩家上一张指令的基础伤害、缓存和状态 → 攻击 9 → 攻击 9。
 *  只复制基础效果，不复制职业资源、生成和递归效果。
 */
class HallucinationEchoRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 48;
    static constexpr int ATTACK = 9;

    explicit HallucinationEchoRole(int maxHealth = MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

   private:
    int phaseTurn = 0;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_HALLUCINATION_ECHO_ROLE_H
