// Classes/core/roles/RoleDeepSeek.h
#pragma once

#include "core/Role.h"

namespace core {

/** @brief DeepS 娘：72 血，玩家角色。 */
class DeepSeekRole final : public PlayerRole {
 public:
  DeepSeekRole();
  const char* SpritePath() const override;
};

}  // namespace core
