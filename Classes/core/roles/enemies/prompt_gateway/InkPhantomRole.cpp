// Classes/core/roles/enemies/prompt_gateway/InkPhantomRole.cpp
#include "core/roles/enemies/prompt_gateway/InkPhantomRole.h"

InkPhantomRole::InkPhantomRole(int maxHealth)
    : Enemy(RoleIdEnum::INK_PHANTOM, "墨影幻灵", maxHealth) {
    // 滑溜是出生自带的被动，和巡检猛禽的「领地意识」一样走 buff 表。
    // 它不按回合衰减，而是「每挨一次伤害减一层」，所以这里只管挂上去，
    // 消耗逻辑在 BaseRole::applySlippery 里。
    addBuff(BuffTypeEnum::SLIPPERY, SLIPPERY_STACKS);
}

// 取模选择本拍，再构造对应意图。段数和附带牌种属于本次行动，统一战斗调度无需按怪物编号分支。
void InkPhantomRole::rollIntent(BattleField& field, int) {
    // 四回合固定循环，第 1 回合是墨迹。
    // 用 field.turn 而不是自己记一个计数器：回合数只有战场一份真相，
    // 记在自己身上会在「复活」「重开」这类场合和战场对不上。
    switch ((field.turn - 1) % 4) {
        case 0:
            setIntent(Intent::attack(INK_BLOT_DAMAGE));
            return;
        case 1:
            // 多段：每段单独过格挡和易伤，不能合成一次 12 点。
            setIntent(Intent::attackMulti(LANCE_DAMAGE, LANCE_HITS));
            return;
        case 2:
            // 打一下，再往弃牌堆洗三张伤口。
            setIntent(Intent::attackAndAddCard(DISMEMBER_DAMAGE, CardIdEnum::WOUND,
                                               DISMEMBER_WOUNDS));
            return;
        default:
            // 唯一的空档：只涨力量，不打人。
            // 力量是永久的，所以拖得越久这个空档越贵。
            setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, PREPARE_STRENGTH));
            return;
    }
}

std::string InkPhantomRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/InkPhantom/portrait.png";
}

const char* InkPhantomRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/InkPhantom/sheets/animations.plist";
}
