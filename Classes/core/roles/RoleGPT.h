// Classes/core/roles/RoleGPT.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_

#include "core/Role.h"

/** @brief GPT 娘：72 血，玩家角色。 */
class GPTRole final : public PlayerRole {
   public:
    GPTRole();
    std::string SpritePath() const override;
    const char* AnimationFile() const override {
        return "characters/GPT/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_
