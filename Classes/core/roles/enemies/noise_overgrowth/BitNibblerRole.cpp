// Classes/core/roles/enemies/noise_overgrowth/BitNibblerRole.cpp
#include "core/roles/enemies/noise_overgrowth/BitNibblerRole.h"

BitNibblerRole::BitNibblerRole(int maxHealth)
    : Enemy(RoleIdEnum::BIT_NIBBLER, "比特啃咬虫", maxHealth) {}

void BitNibblerRole::rollIntent(BattleField& field, int slot) {
    // 单只从第 0 招（顶撞）起手。
    // 两只以上按站位往后错开，避免第一回合全砸输出：
    //   slot 0 → 从第 1 招（犹豫斩击）起手
    //   slot 1 → 从第 2 招（哈气）起手
    const int enemyCount = static_cast<int>(field.enemies.size());
    const int startMove = enemyCount <= 1 ? 0 : (slot + 1) % MOVE_COUNT;

    // turn 从 1 开始，先减 1 再取模。
    const int move = (startMove + field.turn - 1) % MOVE_COUNT;

    switch (move) {
        case 0:
            setIntent(Intent::attack(BUTT_DAMAGE));
            break;
        case 1:
            setIntent(Intent::attackAndBlock(SLICE_DAMAGE, SLICE_BLOCK));
            break;
        default:
            setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, HISS_STRENGTH));
            break;
    }
}

std::string BitNibblerRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/noise_overgrowth/BitNibbler/portrait.png";
}

const char* BitNibblerRole::getAnimationFile() const {
    return "characters/enemies/noise_overgrowth/BitNibbler/sheets/animations.plist";
}
