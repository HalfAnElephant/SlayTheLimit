#pragma once

#include "Role.h"

/** @brief 定义 DeepSeek 娘的初始额度、起始牌组和精灵资源。 */
class RoleDeepSeek final : public Role {
public:
    RoleDeepSeek();
    const char* getSpritePath() const override;
};
