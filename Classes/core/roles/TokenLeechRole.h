// Classes/core/roles/TokenLeechRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H

#include "core/Enemy.h"

/** @brief Token 吸血虫：50 血，敌人。 */
class TokenLeechRole final : public Enemy {
   public:
    TokenLeechRole();
    void rollIntent(int turn) override;
    std::string getSpritePath() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_TOKEN_LEECH_ROLE_H
