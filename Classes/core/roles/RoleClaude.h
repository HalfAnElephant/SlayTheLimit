// Classes/core/roles/RoleClaude.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ROLE_CLAUDE_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ROLE_CLAUDE_H_

#include "core/Role.h"

/** @brief Claude 娘：72 血，玩家角色。 */
class ClaudeRole final : public PlayerRole {
   public:
    ClaudeRole();
    std::string SpritePath() const override;
    const char* AnimationFile() const override {
        return "characters/Claude/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ROLE_CLAUDE_H_
