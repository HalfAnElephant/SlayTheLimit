// Classes/core/roles/enemies/prompt_gateway/ComputeConstructRole.cpp
#include "core/roles/enemies/prompt_gateway/ComputeConstructRole.h"

ComputeConstructRole::ComputeConstructRole(int maxHealth)
    : Enemy(RoleIdEnum::COMPUTE_CONSTRUCT, "算力构装体", maxHealth) {
    // 开局自带护甲。这时候场上还没有敏捷/脆弱，addBlock 的修正都是 0，
    // 所以最终就是 13 点，不会被额外放大或削掉。
    addBlock(START_BLOCK);
    // 人工制品不是负面状态，所以不会被自己挡掉。
    addBuff(BuffTypeEnum::ARTIFACT, START_ARTIFACT);
}

// 先处理首回合，再将第二回合映射为循环起点。这样蓄力只发生在开局，后续取模不会再次进入初始化分支。
void ComputeConstructRole::rollIntent(BattleField& field, int) {
    if (field.turn == 1) {
        setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, CHARGE_STRENGTH));
        return;
    }

    // 第 2 回合起三回合一轮：轰击 → 轰击 → 排出。
    // 用 field.turn 算阶段，不额外存一个 phase 成员：
    // 存了就要保证它和回合数同步，一旦对不上很难查。
    if ((field.turn - 2) % 3 == 2) {
        setIntent(Intent::attackMulti(EXPEL_DAMAGE, EXPEL_HITS));
    } else {
        setIntent(Intent::attackAndBuff(BLAST_DAMAGE, BuffTypeEnum::STRENGTH,
                                        BLAST_STRENGTH));
    }
}

std::string ComputeConstructRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/ComputeConstruct/portrait.png";
}

const char* ComputeConstructRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/ComputeConstruct/sheets/animations.plist";
}
