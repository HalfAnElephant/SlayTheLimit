// Classes/core/roles/playerroles/GPTRole.cpp
// GPT 以 78 点生命进入战斗，静态图路径为空，显示时使用对应动画图集。
// 初始化列表显式选择玩家基类构造函数。进入派生类构造函数体时，生命与费用都已初始化，不能等到函数体内才补构造基类。
#include "core/roles/playerroles/GPTRole.h"

GPTRole::GPTRole() : BasePlayerRole(RoleIdEnum::GPT, "ChatGPT 娘", 78) {}

std::string GPTRole::getSpritePath() const {
    // 使用 getAnimationFile() 提供的完整图集。
    return "";
}
