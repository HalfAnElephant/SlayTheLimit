// Classes/core/roles/playerroles/ClaudeRole.cpp
// Claude 的初始生命为 82，静态路径留空，动画资源由 getAnimationFile 提供。
// 初始化列表显式选择玩家基类构造函数。进入派生类构造函数体时，生命与费用都已初始化，不能等到函数体内才补构造基类。
#include "core/roles/playerroles/ClaudeRole.h"

ClaudeRole::ClaudeRole() : BasePlayerRole(RoleIdEnum::CLAUDE, "Claude 娘", 82) {}

std::string ClaudeRole::getSpritePath() const {
    // 使用 getAnimationFile() 提供的完整图集。
    return "";
}
