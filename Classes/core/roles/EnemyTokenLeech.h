// Classes/core/roles/EnemyTokenLeech.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_

#include "core/Role.h"

namespace core {

/** @brief Token 吸血虫：50 血，敌人。 */
class TokenLeechRole final : public Role {
 public:
  TokenLeechRole();
  bool IsEnemy() const override;
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMY_TOKEN_LEECH_H_
