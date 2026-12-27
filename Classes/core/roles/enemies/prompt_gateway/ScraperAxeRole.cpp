// Classes/core/roles/enemies/prompt_gateway/ScraperAxeRole.cpp
#include "core/roles/enemies/prompt_gateway/ScraperAxeRole.h"

ScraperAxeRole::ScraperAxeRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_AXE, "抓取斧手", maxHealth) {}

// attackAndBlock 的两个数字分别作用于目标和自己。用一种组合意图表达，预告与结算都能保留两部分信息。
void ScraperAxeRole::rollIntent(BattleField& field, int) {
    // 两招交替，第 1 回合是挥击。
    // turn 从 1 开始，先减 1 再取模，奇偶才和「第几回合」对得上。
    if ((field.turn - 1) % 2 == 0) {
        setIntent(Intent::attackAndBlock(SWING_DAMAGE, SWING_BLOCK));
    } else {
        setIntent(Intent::attack(BIG_SWING_DAMAGE));
    }
}

std::string ScraperAxeRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/ScraperAxe/portrait.png";
}

const char* ScraperAxeRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/ScraperAxe/sheets/animations.plist";
}
