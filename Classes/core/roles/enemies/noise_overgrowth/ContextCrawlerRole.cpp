// Classes/core/roles/enemies/noise_overgrowth/ContextCrawlerRole.cpp
#include "core/roles/enemies/noise_overgrowth/ContextCrawlerRole.h"

ContextCrawlerRole::ContextCrawlerRole(int maxHealth)
    : Enemy(RoleIdEnum::CONTEXT_CRAWLER, "上下文蠕虫", maxHealth) {}

void ContextCrawlerRole::rollIntent(BattleField& field, int) {
    // 第 1 回合只有一发酸液黏球，不吸气。
    if (field.turn == 1) {
        setIntent(Intent::attack(GOOP_DAMAGE));
        return;
    }
    // 之后是「吸气 → 黏球 → 黏球」三回合循环。
    // turn 2 对应循环第 0 步（吸气），turn 3、4 是两步黏球。
    const int step = (field.turn - 2) % 3;
    if (step == 0) {
        setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, INHALE_STRENGTH));
    } else {
        setIntent(Intent::attack(GOOP_DAMAGE));
    }
}

std::string ContextCrawlerRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/ContextCrawler/portrait.png";
}

const char* ContextCrawlerRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/ContextCrawler/sheets/animations.plist";
}
