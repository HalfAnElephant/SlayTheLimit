// Classes/core/Enemy.cpp
#include "core/Role.h"

#include <utility>

Enemy::Enemy(RoleId id, std::string name, int max_hp, int slot)
    : Role(id, std::move(name), max_hp),
      slot_(slot),
      turn_(0) {}  // 刚进场，还没行动过
