// Classes/core/roles/playerroles/ClaudeRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H

#include "core/roles/BaseRole.h"

/** @brief Claude 娘：82 血，玩家角色。 */
class ClaudeRole final : public BasePlayerRole {
   public:
    ClaudeRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/Claude/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H
