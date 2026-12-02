// Classes/core/roles/playerroles/DeepSeekRole.cpp
#include "core/roles/playerroles/DeepSeekRole.h"

DeepSeekRole::DeepSeekRole()
    : BasePlayerRole(RoleIdEnum::DEEP_SEEK, "DeepSeek 娘", 72) {}

std::string DeepSeekRole::getSpritePath() const {
    return "characters/DeepSeek/deepseek.png";
}
