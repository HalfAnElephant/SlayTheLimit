// Classes/core/roles/enemies/prompt_gateway/HallucinationEyeRole.cpp
#include "core/roles/enemies/prompt_gateway/HallucinationEyeRole.h"

HallucinationEyeRole::HallucinationEyeRole(int maxHealth)
    : Enemy(RoleIdEnum::HALLUCINATION_EYE, "幻觉之眼", maxHealth) {}

// addCards 保存牌种和数量，真正写入牌区由执行流程负责。召唤者无需代替这只眼睛管理后续行动。
void HallucinationEyeRole::rollIntent(BattleField& field, int) {
    // 站位不影响出招，这里不看 slot。
    // 每回合都是同一招：牵制。洗牌目标由战场的弃牌堆决定。
    (void)field;
    setIntent(Intent::addCards(CardIdEnum::DIZZY, DIZZY_CARDS));
}

std::string HallucinationEyeRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/HallucinationEye/portrait.png";
}

const char* HallucinationEyeRole::getAnimationFile() const {
    // 爪牙也有专属帧动画，五套齐全。
    // 静态立绘仍然保留：动画文件缺失时 AnimatedRoleSprite 会退回它。
    return "characters/enemies/prompt_gateway/HallucinationEye/sheets/"
           "animations.plist";
}
