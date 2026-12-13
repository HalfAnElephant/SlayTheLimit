// Classes/core/roles/enemies/noise_overgrowth/RequestNoiseSwarmRole.cpp
#include "core/roles/enemies/noise_overgrowth/RequestNoiseSwarmRole.h"

RequestNoiseSwarmRole::RequestNoiseSwarmRole(int maxHealth)
    : Enemy(RoleIdEnum::REQUEST_NOISE_SWARM, "请求噪声团", maxHealth) {
    // 自带滑溜 1：第一次失去生命时只扣 1 点。
    // 在构造函数里挂，所以战斗一开始它就已经在身上了。
    addBuff(BuffTypeEnum::SLIPPERY, SLIPPERY_STACKS);
}

void RequestNoiseSwarmRole::rollIntent(BattleField& field, int slot) {
    // 首回合按站位决定起手：中间那只用旋风，两侧用刺击。
    // 站位固定取 slot == 1，不管场上实际有几只。
    if (field.turn == 1) {
        if (slot == 1) {
            setIntent(Intent::attackMulti(WHIRLWIND_DAMAGE, WHIRLWIND_HITS));
            // 大动作刚用过，下一手该刺击了。
            nextIsBig = false;
        } else {
            setIntent(Intent::attackAndAddCard(JAB_DAMAGE, CardIdEnum::DIZZY, 1));
            nextIsBig = true;
        }
        return;
    }

    // 之后严格交替：刺击 ↔ 大动作。
    if (nextIsBig) {
        useBigMove(field);
        nextIsBig = false;
    } else {
        setIntent(Intent::attackAndAddCard(JAB_DAMAGE, CardIdEnum::DIZZY, 1));
        nextIsBig = true;
    }
}

void RequestNoiseSwarmRole::useBigMove(BattleField& field) {
    // 锐利凝视是单发高伤，旋风是三段小伤。
    if (nextRandom(field, 2) == 0) {
        setIntent(Intent::attack(GAZE_DAMAGE));
    } else {
        setIntent(Intent::attackMulti(WHIRLWIND_DAMAGE, WHIRLWIND_HITS));
    }
}

std::string RequestNoiseSwarmRole::getSpritePath() const {
    return "characters/enemies/noise_overgrowth/RequestNoiseSwarm/portrait.png";
}

const char* RequestNoiseSwarmRole::getAnimationFile() const {
    // 刺击会同时向弃牌堆加入一张晕眩。
    return "characters/enemies/noise_overgrowth/RequestNoiseSwarm/sheets/animations.plist";
}
