// Classes/core/roles/RoleGpt.cpp
#include "core/roles/RoleGpt.h"

namespace core {

GptRole::GptRole() : PlayerRole(RoleId::kGpt, u8"GPT 娘", 72) {}

const char* GptRole::SpritePath() const {
  return "characters/GPT/gpt.png";
}

}  // namespace core
