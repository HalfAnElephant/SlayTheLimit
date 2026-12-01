// Classes/core/roles/RoleGPT.cpp
#include "core/roles/RoleGPT.h"

GPTRole::GPTRole() : PlayerRole(RoleId::kGPT, "ChatGPT 娘", 72) {}

std::string GPTRole::SpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
