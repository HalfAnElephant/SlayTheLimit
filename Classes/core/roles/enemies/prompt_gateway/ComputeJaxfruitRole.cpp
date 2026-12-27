// Classes/core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.cpp
#include "core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.h"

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
    return "characters/enemies/prompt_gateway/ComputeJaxfruit/portrait.png";
}

const char* ComputeJaxfruitRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/ComputeJaxfruit/sheets/animations.plist";
}
