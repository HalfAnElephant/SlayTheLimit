// Classes/core/roles/enemies/prompt_gateway/BitNibblerRole.cpp
#include "core/roles/enemies/prompt_gateway/BitNibblerRole.h"

BitNibblerRole::BitNibblerRole(int maxHealth)
    : Enemy(RoleIdEnum::BIT_NIBBLER, "比特啃咬虫", maxHealth) {}

// turn 从 1 开始，先减 1 使首回合偏移为零。startMove 只确定起点，后续无需维护另一个可变计数器。
void BitNibblerRole::rollIntent(BattleField& field, int slot) {
    // 单只从第 0 招（顶撞）起手。
    // 两只以上按站位往后错开，避免第一回合全砸输出：
    //   slot 0 → 从第 1 招（犹豫斩击）起手
    //   slot 1 → 从第 2 招（哈气）起手
    const int enemyCount = field.getEnemyCount();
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
    return "characters/enemies/prompt_gateway/BitNibbler/portrait.png";
}

const char* BitNibblerRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/BitNibbler/sheets/animations.plist";
}
