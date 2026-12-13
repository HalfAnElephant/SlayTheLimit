// Classes/core/roles/playerroles/GPTRole.cpp
#include "core/roles/playerroles/GPTRole.h"

GPTRole::GPTRole() : BasePlayerRole(RoleIdEnum::GPT, "ChatGPT 娘", 78) {}

std::string GPTRole::getSpritePath() const {
    // 使用 getAnimationFile() 提供的完整图集。
    return "";
}
