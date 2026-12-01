// Classes/core/roles/NoiseSwarmRole.cpp
#include "core/roles/NoiseSwarmRole.h"

NoiseSwarmRole::NoiseSwarmRole()
    : Enemy(RoleIdEnum::NOISE_SWARM, "请求噪声团", 30) {}

void NoiseSwarmRole::rollIntent(int turn) {
    // 最笨的敌人：不看回合数，每回合对全体玩家造成 5 点伤害。
    setIntent(Intent::attack(5));
}

std::string NoiseSwarmRole::getSpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
