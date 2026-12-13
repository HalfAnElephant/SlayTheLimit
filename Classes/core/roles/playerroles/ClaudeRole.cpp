// Classes/core/roles/playerroles/ClaudeRole.cpp
#include "core/roles/playerroles/ClaudeRole.h"

ClaudeRole::ClaudeRole() : BasePlayerRole(RoleIdEnum::CLAUDE, "Claude 娘", 82) {}

std::string ClaudeRole::getSpritePath() const {
    // 使用 getAnimationFile() 提供的完整图集。
    return "";
}
