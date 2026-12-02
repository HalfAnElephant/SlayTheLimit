// Classes/core/roles/playerroles/BasePlayerRole.cpp
#include "core/roles/playerroles/BasePlayerRole.h"

#include <utility>

BasePlayerRole::BasePlayerRole(
    RoleIdEnum id, std::string name, int maxHealth, int maxEnergy)
    : BaseRole(id, std::move(name), maxHealth),
      maxEnergy(maxEnergy),
      energy(maxEnergy) {}  // 开局满费用

bool BasePlayerRole::spendEnergy(int cost) {
    if (cost < 0 || energy < cost) {
        return false;
    }
    energy -= cost;
    return true;
}
