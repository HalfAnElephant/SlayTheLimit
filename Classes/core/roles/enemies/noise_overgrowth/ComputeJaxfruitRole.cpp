// Classes/core/roles/enemies/noise_overgrowth/ComputeJaxfruitRole.cpp
#include "core/roles/enemies/noise_overgrowth/ComputeJaxfruitRole.h"

ComputeJaxfruitRole::ComputeJaxfruitRole(int maxHealth)
    : Enemy(RoleIdEnum::COMPUTE_JAXFRUIT, "算力果实", maxHealth) {}

void ComputeJaxfruitRole::rollIntent(BattleField& field, int) {
    // 只有一招，回合数和站位都不看。
    // 参数照样写全，否则 -Wunused-parameter 会报警告。
    setIntent(Intent::attackAndBuff(ORB_DAMAGE, BuffTypeEnum::STRENGTH,
                                    ORB_STRENGTH));
}

std::string ComputeJaxfruitRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ComputeJaxfruit/portrait.png";
}

const char* ComputeJaxfruitRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ComputeJaxfruit/sheets/animations.plist";
}
