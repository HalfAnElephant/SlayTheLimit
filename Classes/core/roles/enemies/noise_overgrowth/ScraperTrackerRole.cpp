// Classes/core/roles/enemies/noise_overgrowth/ScraperTrackerRole.cpp
#include "core/roles/enemies/noise_overgrowth/ScraperTrackerRole.h"

ScraperTrackerRole::ScraperTrackerRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_TRACKER, "抓取追踪手", maxHealth) {}

void ScraperTrackerRole::rollIntent(BattleField& field, int) {
    // 只有第一回合是「追踪」，之后一直是「放狗」，不用记任何状态。
    if (field.turn == 1) {
        // 脆弱是给玩家的减益，所以走 debuffPlayers。
        // 意图执行时会带上 &self 作为施加者，但脆弱不绑定来源，
        // 施加者死了也不会解除。
        setIntent(Intent::debuffPlayers(BuffTypeEnum::FRAIL, TRACK_FRAIL));
    } else {
        setIntent(Intent::attack(UNLEASH_DAMAGE));
    }
}

std::string ScraperTrackerRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ScraperTracker/portrait.png";
}

const char* ScraperTrackerRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ScraperTracker/sheets/animations.plist";
}
