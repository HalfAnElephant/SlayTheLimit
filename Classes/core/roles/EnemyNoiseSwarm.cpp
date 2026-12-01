// Classes/core/roles/EnemyNoiseSwarm.cpp
#include "core/roles/EnemyNoiseSwarm.h"

namespace core {

NoiseSwarmRole::NoiseSwarmRole() : Role(RoleId::kNoiseSwarm, "请求噪声团", 30) {}

bool NoiseSwarmRole::IsEnemy() const { return true; }

std::string NoiseSwarmRole::SpritePath() const {
  // 等待 framesheet 资源就绪，暂时不指定立绘。
  return "";
}

}  // namespace core
