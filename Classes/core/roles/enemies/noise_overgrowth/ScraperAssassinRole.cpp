// Classes/core/roles/enemies/noise_overgrowth/ScraperAssassinRole.cpp
#include "core/roles/enemies/noise_overgrowth/ScraperAssassinRole.h"

ScraperAssassinRole::ScraperAssassinRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_ASSASSIN, "抓取刺客", maxHealth) {}

void ScraperAssassinRole::rollIntent(BattleField& field, int) {
    // 只有一招，回合数和站位都不看。
    // 参数照样要写全，否则 -Wunused-parameter 会报警告。
    setIntent(Intent::attack(KILLSHOT_DAMAGE));
}

std::string ScraperAssassinRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ScraperAssassin/portrait.png";
}

const char* ScraperAssassinRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ScraperAssassin/sheets/animations.plist";
}
