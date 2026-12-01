// Classes/core/roles/RoleGpt.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_

#include "core/Role.h"

namespace core {

/** @brief GPT 娘：72 血，玩家角色。 */
class GptRole final : public PlayerRole {
 public:
  GptRole();
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ROLE_GPT_H_
