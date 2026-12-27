// Classes/core/roles/enemies/prompt_gateway/BugSporeRole.cpp
#include "core/roles/enemies/prompt_gateway/BugSporeRole.h"

BugSporeRole::BugSporeRole(int maxHealth)
    : Enemy(RoleIdEnum::BUG_SPORE, "缺陷孢子", maxHealth) {}

// nextRandom 消耗战场的随机序列，刷新意图提示应读已有结果。再次调用 rollIntent 可能改变本回合乃至后续抽样。
void BugSporeRole::rollIntent(BattleField& field, int) {
    // 首回合只在「脆弱孢子 / 猛砸」里二选一。
    // 易伤孢子要第 2 次行动才解锁，所以首回合不会出现。
    if (field.turn == 1) {
        useMove(nextRandom(field, 2) == 0 ? MoveEnum::FRAIL_SPORES
                                         : MoveEnum::SMASH,
                field.turn);
        return;
    }

    // 把当前可用的招式收进数组，再等概率挑一个。
    // 这样冷却越多的招式，被抽到的概率就越高，不需要额外的权重表。
    MoveEnum options[3];
    int count = 0;
    if (field.turn - lastVulnerableTurn >= VULNERABLE_COOLDOWN) {
        options[count++] = MoveEnum::VULNERABLE_SPORES;
    }
    if (field.turn - lastFrailTurn >= FRAIL_COOLDOWN) {
        options[count++] = MoveEnum::FRAIL_SPORES;
    }
    if (!lastWasSmash) {
        options[count++] = MoveEnum::SMASH;
    }

    // count 至少为 1：猛砸最多被禁一回合，不可能三招全不可用。
    useMove(options[nextRandom(field, count)], field.turn);
}

void BugSporeRole::useMove(MoveEnum move, int turn) {
    // 只有猛砸会锁住下一回合的自己，其余招式出完就解除锁定。
    lastWasSmash = (move == MoveEnum::SMASH);

    switch (move) {
        case MoveEnum::VULNERABLE_SPORES:
            lastVulnerableTurn = turn;
            setIntent(Intent::debuffPlayers(BuffTypeEnum::VULNERABLE,
                                            VULNERABLE_SPORES_STACKS));
            return;

        case MoveEnum::FRAIL_SPORES:
            lastFrailTurn = turn;
            // 伤害和脆弱在同一个意图里：先结算伤害，再上脆弱，
            // 所以这一下不会吃到本次才上的脆弱。
            setIntent(Intent::attackAndDebuff(FRAIL_SPORES_DAMAGE,
                                              BuffTypeEnum::FRAIL,
                                              FRAIL_SPORES_STACKS));
            return;

        case MoveEnum::SMASH:
            setIntent(Intent::attack(SMASH_DAMAGE));
            return;
    }
}

std::string BugSporeRole::getSpritePath() const {
    // 占位立绘。画好之后直接替换同名文件即可，不用改代码。
    return "characters/enemies/prompt_gateway/BugSpore/portrait.png";
}

const char* BugSporeRole::getAnimationFile() const {
    return "characters/enemies/prompt_gateway/BugSpore/sheets/animations.plist";
}
