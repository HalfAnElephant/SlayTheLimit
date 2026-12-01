// Classes/core/roles/RoleDeepSeek.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_ROLE_DEEP_SEEK_H_
#define SLAY_THE_LIMIT_CORE_ROLES_ROLE_DEEP_SEEK_H_

#include "core/Role.h"

namespace core {

/** @brief DeepS 娘：72 血，玩家角色。 */
class DeepSeekRole final : public PlayerRole {
 public:
  DeepSeekRole();
  std::string SpritePath() const override;
};

}  // namespace core

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ROLE_DEEP_SEEK_H_
