// Classes/core/roles/RoleClaude.cpp
#include "core/roles/RoleClaude.h"

namespace core {

ClaudeRole::ClaudeRole() : PlayerRole(RoleId::kClaude, "Claude 娘", 72) {}

std::string ClaudeRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
