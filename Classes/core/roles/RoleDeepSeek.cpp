// Classes/core/roles/RoleDeepSeek.cpp
#include "core/roles/RoleDeepSeek.h"

namespace core {

DeepSeekRole::DeepSeekRole()
    : PlayerRole(RoleId::kDeepSeek, u8"DeepS 娘", 72) {}

const char* DeepSeekRole::SpritePath() const {
  return "characters/DeepSeek/deepseek.png";
}

}  // namespace core
