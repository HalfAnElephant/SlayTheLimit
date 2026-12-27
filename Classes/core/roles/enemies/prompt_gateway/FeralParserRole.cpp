// Classes/core/roles/enemies/prompt_gateway/FeralParserRole.cpp
#include "core/roles/enemies/prompt_gateway/FeralParserRole.h"

FeralParserRole::FeralParserRole(int maxHealth)
    : Enemy(RoleIdEnum::FERAL_PARSER, "原始解析兽", maxHealth) {}

// lastMove 用招式枚举表达，能直接区分 CLAW 与 RIP。仅记上次伤害会把平衡性调值和选招规则耦合起来。
void FeralParserRole::rollIntent(BattleField& field, int) {
    // 站位对这只怪没有影响，第二个参数直接丢掉。
    if (field.turn == 1) {
        lastMove = MoveEnum::CLAW;
        setIntent(Intent::attackMulti(CLAW_DAMAGE, CLAW_HITS));
        return;
    }

    // 候选池：除了上一手以外的所有招，怒吼额外要求还没用过。
    // 池子最多 3 项，用定长数组就够，不必上 std::vector。
    MoveEnum candidates[3];
    int count = 0;
    if (lastMove != MoveEnum::CLAW) {
        candidates[count++] = MoveEnum::CLAW;
    }
    if (lastMove != MoveEnum::RIP) {
        candidates[count++] = MoveEnum::RIP;
    }
    if (lastMove != MoveEnum::ROAR && !roarUsed) {
        candidates[count++] = MoveEnum::ROAR;
    }

    // 池子至少有一项：三招里最多排除两招（上一手 + 已经用过的怒吼）。
    lastMove = candidates[nextRandom(field, count)];

    switch (lastMove) {
        case MoveEnum::CLAW:
            setIntent(Intent::attackMulti(CLAW_DAMAGE, CLAW_HITS));
            break;
        case MoveEnum::RIP:
            setIntent(Intent::attack(RIP_DAMAGE));
            break;
        case MoveEnum::ROAR:
            // 只在这里置位，保证整场最多一次。
            roarUsed = true;
            setIntent(Intent::debuffPlayers(BuffTypeEnum::VULNERABLE,
                                            ROAR_VULNERABLE));
            break;
    }
}

std::string FeralParserRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/FeralParser/portrait.png";
}

const char* FeralParserRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/FeralParser/sheets/animations.plist";
}
