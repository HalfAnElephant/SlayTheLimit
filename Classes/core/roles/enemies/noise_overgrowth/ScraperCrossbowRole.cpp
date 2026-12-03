// Classes/core/roles/enemies/noise_overgrowth/ScraperCrossbowRole.cpp
#include "core/roles/enemies/noise_overgrowth/ScraperCrossbowRole.h"

ScraperCrossbowRole::ScraperCrossbowRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_CROSSBOW, "抓取弩手", maxHealth) {}

void ScraperCrossbowRole::rollIntent(BattleField& field, int slot) {
    // 装填 ↔ 射击！ 交替，第 1 回合是装填。
    if ((field.turn - 1) % 2 == 0) {
        // 格挡加在自己身上，所以要把自己的站位传进去。
        // defend 的目标位为空或已阵亡时整条意图作废，不会误加到别人头上。
        setIntent(Intent::defend(RELOAD_BLOCK, slot));
    } else {
        setIntent(Intent::attack(FIRE_DAMAGE));
    }
}

std::string ScraperCrossbowRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ScraperCrossbow/portrait.png";
}

const char* ScraperCrossbowRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ScraperCrossbow/sheets/animations.plist";
}
