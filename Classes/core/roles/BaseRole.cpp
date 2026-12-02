// Classes/core/roles/BaseRole.cpp
#include "core/roles/BaseRole.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

// 工厂是唯一需要认识所有具体角色的地方。
#include "core/roles/NoiseSwarmRole.h"
#include "core/roles/TokenLeechRole.h"
#include "core/roles/ClaudeRole.h"
#include "core/roles/DeepSeekRole.h"
#include "core/roles/GPTRole.h"

BaseRole::BaseRole(RoleIdEnum id, std::string name, int maxHealth)
    : id(id),
      name(std::move(name)),
      maxHealth(maxHealth),
      health(maxHealth),
      block(0) {}

void BaseRole::takeDamage(int amount) {
    if (amount <= 0)
        return;
    // 先由格挡吸收，剩下的部分才扣血。
    const int absorbed = std::min(block, amount);
    block -= absorbed;
    health -= amount - absorbed;
    if (health < 0)
        health = 0;  // 不允许负数血量
}

void BaseRole::addBlock(int amount) {
    if (amount <= 0)
        return;
    block += amount;
}

void BaseRole::heal(int amount) {
    if (amount <= 0)
        return;
    health += amount;
    if (health > maxHealth)
        health = maxHealth;  // 不能超过上限
}

std::unique_ptr<BaseRole> createRole(RoleIdEnum id) {
    switch (id) {
        case RoleIdEnum::DEEP_SEEK:
            return std::make_unique<DeepSeekRole>();
        case RoleIdEnum::GPT:
            return std::make_unique<GPTRole>();
        case RoleIdEnum::CLAUDE:
            return std::make_unique<ClaudeRole>();
        case RoleIdEnum::NOISE_SWARM:
            return std::make_unique<NoiseSwarmRole>();
        case RoleIdEnum::TOKEN_LEECH:
            return std::make_unique<TokenLeechRole>();
    }
    throw std::invalid_argument("unknown role ID");
}
