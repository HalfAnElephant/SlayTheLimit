// Classes/core/roles/RoleClaude.h
#pragma once

#include "core/Role.h"

namespace core {

/** @brief Claude 娘：72 血，玩家角色。 */
class ClaudeRole final : public PlayerRole {
 public:
  ClaudeRole();
  const char* SpritePath() const override;
};

}  // namespace core
