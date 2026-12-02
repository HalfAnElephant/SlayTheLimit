// Classes/core/roles/playerroles/ClaudeRole.cpp
#include "core/roles/playerroles/ClaudeRole.h"

ClaudeRole::ClaudeRole() : BasePlayerRole(RoleIdEnum::CLAUDE, "Claude 娘", 72) {}

std::string ClaudeRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
