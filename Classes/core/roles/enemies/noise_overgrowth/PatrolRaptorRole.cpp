// Classes/core/roles/enemies/noise_overgrowth/PatrolRaptorRole.cpp
#include "core/roles/enemies/noise_overgrowth/PatrolRaptorRole.h"

PatrolRaptorRole::PatrolRaptorRole(int maxHealth)
    : Enemy(RoleIdEnum::PATROL_RAPTOR, "巡检猛禽", maxHealth) {
    // 领地意识是常驻被动，出生就挂上。
    // 它的结算时机由 BuffInfo 的 timing 决定（TURN_END），
    // 所以这只怪自己不用写任何「回合结束」的代码。
    addBuff(BuffTypeEnum::TERRITORIAL, TERRITORIAL_STACKS);
}

void PatrolRaptorRole::rollIntent(BattleField& field, int) {
    // 飞扑 ↔ 啄击 交替，第 1 回合是飞扑。
    if ((field.turn - 1) % 2 == 0) {
        setIntent(Intent::attack(SWOOP_DAMAGE));
    } else {
        // 啄击是 3 段，每段单独结算格挡和易伤，
        // 所以不能写成一次 9 点——那样会被格挡吃掉太多。
        setIntent(Intent::attackMulti(PECK_DAMAGE, PECK_HITS));
    }
}

std::string PatrolRaptorRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/PatrolRaptor/portrait.png";
}

const char* PatrolRaptorRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/PatrolRaptor/sheets/animations.plist";
}
