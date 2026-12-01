// Classes/core/roles/NoiseSwarmRole.cpp
#include "core/roles/NoiseSwarmRole.h"

NoiseSwarmRole::NoiseSwarmRole()
    : BaseRole(RoleIdEnum::NOISE_SWARM, "请求噪声团", 30) {}

bool NoiseSwarmRole::isEnemy() const {
    return true;
}

std::string NoiseSwarmRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
