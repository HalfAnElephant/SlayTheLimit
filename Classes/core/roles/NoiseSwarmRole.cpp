// Classes/core/roles/NoiseSwarmRole.cpp
#include "core/roles/NoiseSwarmRole.h"

NoiseSwarmRole::NoiseSwarmRole()
    : Enemy(RoleIdEnum::NOISE_SWARM, "请求噪声团", 30) {}

void NoiseSwarmRole::rollIntent(int) {
    setIntent(Intent::attack(5));
}

std::string NoiseSwarmRole::getSpritePath() const {
    return "characters/NoiseSwarm/portrait.png";
}
