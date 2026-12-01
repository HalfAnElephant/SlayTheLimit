#pragma once

#include "Role.h"

/** @brief 定义 GPT 娘的初始额度、起始牌组和精灵资源。 */
class RoleGPT final : public Role {
   public:
    RoleGPT();
    const char* getSpritePath() const override;
};
