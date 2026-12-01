// Classes/core/roles/RoleDeepSeek.cpp
#include "core/roles/RoleDeepSeek.h"

DeepSeekRole::DeepSeekRole()
    : PlayerRole(RoleId::kDeepSeek, "DeepSeek 娘", 72) {}

std::string DeepSeekRole::SpritePath() const {
    return "characters/DeepSeek/deepseek.png";
}
