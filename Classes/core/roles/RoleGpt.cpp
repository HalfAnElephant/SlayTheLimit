// Classes/core/roles/RoleGpt.cpp
#include "core/roles/RoleGpt.h"

namespace core {

GptRole::GptRole() : PlayerRole(RoleId::kGpt, "ChatGPT 娘", 72) {}

std::string GptRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
