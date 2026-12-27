// Classes/core/roles/enemies/prompt_gateway/ScraperBruteRole.cpp
#include "core/roles/enemies/prompt_gateway/ScraperBruteRole.h"

ScraperBruteRole::ScraperBruteRole(int maxHealth)
    : Enemy(RoleIdEnum::SCRAPER_BRUTE, "抓取暴徒", maxHealth) {}

// buffSelf 明确施加对象，避免把力量交给玩家。强化回合没有直接攻击，实际威胁会体现在下一次伤害结算。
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
    return "characters/enemies/prompt_gateway/ScraperBrute/portrait.png";
}

const char* ScraperBruteRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/ScraperBrute/sheets/animations.plist";
}
