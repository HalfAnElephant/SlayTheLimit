// Classes/core/roles/playerroles/DeepSeekRole.cpp
// DeepSeek 的初始生命为 72，同时提供静态图和动画图集的路径。
// 初始化列表显式选择玩家基类构造函数。进入派生类构造函数体时，生命与费用都已初始化，不能等到函数体内才补构造基类。
#include "core/roles/playerroles/DeepSeekRole.h"

DeepSeekRole::DeepSeekRole()
    : BasePlayerRole(RoleIdEnum::DEEP_SEEK, "DeepSeek 娘", 72) {}

std::string DeepSeekRole::getSpritePath() const {
    return "characters/DeepSeek/deepseek.png";
}
