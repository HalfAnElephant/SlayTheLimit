// Classes/core/PlayerRole.cpp
#include "core/PlayerRole.h"

#include <utility>

namespace core {

PlayerRole::PlayerRole(RoleId id, std::string name, int max_hp, int max_energy)
    : Role(id, std::move(name), max_hp),
      max_energy_(max_energy),
      energy_(max_energy) {}  // 开局满费用

bool PlayerRole::SpendEnergy(int cost) {
  if (cost < 0 || energy_ < cost) return false;
  energy_ -= cost;
  return true;
}

}  // namespace core
