// Classes/core/roles/RoleGpt.h
#pragma once

#include "core/Role.h"

namespace core {

/** @brief GPT 娘：72 血，玩家角色。 */
class GptRole final : public PlayerRole {
 public:
  GptRole();
  const char* SpritePath() const override;
};

}  // namespace core
