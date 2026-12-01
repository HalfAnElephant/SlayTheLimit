// Classes/core/roles/DeepSeekRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_DEEP_SEEK_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_DEEP_SEEK_ROLE_H

#include "core/BaseRole.h"

/** @brief DeepSeek 娘：72 血，玩家角色。 */
class DeepSeekRole final : public BasePlayerRole {
   public:
    DeepSeekRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/DeepSeek/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_DEEP_SEEK_ROLE_H
