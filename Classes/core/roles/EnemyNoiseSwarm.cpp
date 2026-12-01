// Classes/core/roles/EnemyNoiseSwarm.cpp
#include "core/roles/EnemyNoiseSwarm.h"

NoiseSwarmRole::NoiseSwarmRole()
    : Enemy(RoleId::kNoiseSwarm, "请求噪声团", 30, 0) {}

std::string NoiseSwarmRole::SpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
