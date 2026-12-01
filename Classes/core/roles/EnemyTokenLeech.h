// Classes/core/roles/EnemyTokenLeech.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_

#include "core/Role.h"

/** @brief Token 吸血虫：50 血，敌人。 */
class TokenLeechRole final : public Enemy {
   public:
    TokenLeechRole();
    void RollIntent(int turn) override;
    std::string SpritePath() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_
