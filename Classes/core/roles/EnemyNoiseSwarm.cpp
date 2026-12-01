// Classes/core/roles/EnemyNoiseSwarm.cpp
#include "core/roles/EnemyNoiseSwarm.h"

NoiseSwarmRole::NoiseSwarmRole()
    : Enemy(RoleId::kNoiseSwarm, "请求噪声团", 30) {}

void NoiseSwarmRole::RollIntent(int turn) {
    // 最笨的敌人：不看回合数，每回合对全体玩家造成 5 点伤害。
    SetIntent(Intent::Attack(5));
}

std::string NoiseSwarmRole::SpritePath() const {
    // 等待 framesheet 资源就绪，暂时不指定立绘。
    return "";
}
