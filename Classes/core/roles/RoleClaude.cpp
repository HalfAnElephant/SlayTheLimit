// Classes/core/roles/RoleClaude.cpp
#include "core/roles/RoleClaude.h"

namespace core {

ClaudeRole::ClaudeRole() : PlayerRole(RoleId::kClaude, u8"Claude 娘", 72) {}

const char* ClaudeRole::SpritePath() const {
  return "characters/Claude/claude.png";
}

}  // namespace core
