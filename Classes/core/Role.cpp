// Classes/core/Role.cpp
#include "core/Role.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

// 工厂是唯一需要认识所有具体角色的地方。
#include "core/roles/EnemyNoiseSwarm.h"
#include "core/roles/EnemyTokenLeech.h"
#include "core/roles/RoleClaude.h"
#include "core/roles/RoleDeepSeek.h"
#include "core/roles/RoleGPT.h"

Role::Role(RoleId id, std::string name, int max_hp)
    : id_(id),
      name_(std::move(name)),
      max_hp_(max_hp),
      hp_(max_hp),
      block_(0) {}

void Role::TakeDamage(int amount) {
    if (amount <= 0)
        return;
    // 先由格挡吸收，剩下的部分才扣血。
    const int absorbed = std::min(block_, amount);
    block_ -= absorbed;
    hp_ -= amount - absorbed;
    if (hp_ < 0)
        hp_ = 0;  // 不允许负数血量
}

void Role::AddBlock(int amount) {
    if (amount <= 0)
        return;
    block_ += amount;
}

void Role::Heal(int amount) {
    if (amount <= 0)
        return;
    hp_ += amount;
    if (hp_ > max_hp_)
        hp_ = max_hp_;  // 不能超过上限
}

std::unique_ptr<Role> CreateRole(RoleId id) {
    switch (id) {
        case RoleId::kDeepSeek:
            return std::make_unique<DeepSeekRole>();
        case RoleId::kGPT:
            return std::make_unique<GPTRole>();
        case RoleId::kClaude:
            return std::make_unique<ClaudeRole>();
        case RoleId::kNoiseSwarm:
            return std::make_unique<NoiseSwarmRole>();
        case RoleId::kTokenLeech:
            return std::make_unique<TokenLeechRole>();
    }
    throw std::invalid_argument("unknown RoleId");
}