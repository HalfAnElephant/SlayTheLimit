// Classes/core/roles/TokenLeechRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H

#include "core/roles/BaseRole.h"

/** @brief Token 吸血虫：50 血，敌人。 */
class TokenLeechRole final : public BaseRole {
   public:
    TokenLeechRole();
    bool isEnemy() const override;
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/TokenLeech/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H
