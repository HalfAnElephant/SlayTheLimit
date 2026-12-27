// Classes/core/roles/playerroles/BasePlayerRole.cpp
// 初始化列表先构造角色基类，再按声明顺序初始化费用成员。扣费先排除负数和余额不足，避免负费用变成加费，也使失败时余额不变。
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
