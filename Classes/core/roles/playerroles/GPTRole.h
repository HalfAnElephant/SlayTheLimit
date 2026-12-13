// Classes/core/roles/playerroles/GPTRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H

#include "core/roles/BaseRole.h"

/** @brief GPT 娘：78 血，玩家角色。 */
class GPTRole final : public BasePlayerRole {
   public:
    GPTRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/GPT/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H
