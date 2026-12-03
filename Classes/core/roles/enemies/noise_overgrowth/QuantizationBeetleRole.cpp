// Classes/core/roles/enemies/noise_overgrowth/QuantizationBeetleRole.cpp
#include "core/roles/enemies/noise_overgrowth/QuantizationBeetleRole.h"

QuantizationBeetleRole::QuantizationBeetleRole(int maxHealth)
    : Enemy(RoleIdEnum::QUANTIZATION_BEETLE, "量化甲虫", maxHealth) {}

void QuantizationBeetleRole::rollIntent(BattleField& field, int) {
    // 第 1 回合先缩小，之后才进入攻击循环。
    if (field.turn == 1) {
        setIntent(Intent::debuffPlayers(BuffTypeEnum::SHRINK, SHRINK_STACKS));
        return;
    }
    // 大啃 ↔ 践踏 交替：turn 2 大啃，turn 3 践踏，turn 4 大啃……
    if ((field.turn - 2) % 2 == 0) {
        setIntent(Intent::attack(CHOMP_DAMAGE));
    } else {
        setIntent(Intent::attack(STOMP_DAMAGE));
    }
}

std::string QuantizationBeetleRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/QuantizationBeetle/portrait.png";
}

const char* QuantizationBeetleRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/QuantizationBeetle/sheets/animations.plist";
}
