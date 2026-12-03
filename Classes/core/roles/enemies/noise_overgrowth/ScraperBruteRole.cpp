// Classes/core/roles/enemies/noise_overgrowth/ScraperBruteRole.cpp
#include "core/roles/enemies/noise_overgrowth/ScraperBruteRole.h"

ScraperBruteRole::ScraperBruteRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_BRUTE, "抓取暴徒", maxHealth) {}

void ScraperBruteRole::rollIntent(BattleField& field, int) {
    // 殴打 ↔ 怒吼 交替，第 1 回合是殴打。
    if ((field.turn - 1) % 2 == 0) {
        setIntent(Intent::attack(BEAT_DAMAGE));
    } else {
        // 力量是永久累加的：buffSelf 走的是 STRENGTH，
        // 它的 BuffInfo 里 decays = false，所以每轮结束都不会掉层。
        setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, ROAR_STRENGTH));
    }
}

std::string ScraperBruteRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ScraperBrute/portrait.png";
}

const char* ScraperBruteRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ScraperBrute/sheets/animations.plist";
}
