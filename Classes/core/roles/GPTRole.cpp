// Classes/core/roles/GPTRole.cpp
#include "core/roles/GPTRole.h"

GPTRole::GPTRole() : BasePlayerRole(RoleIdEnum::GPT, "ChatGPT 娘", 72) {}

std::string GPTRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
