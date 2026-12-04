// Classes/core/roles/enemies/noise_overgrowth/ProtocolBeastRole.cpp
#include "core/roles/enemies/noise_overgrowth/ProtocolBeastRole.h"

ProtocolBeastRole::ProtocolBeastRole(int maxHealth)
    : Enemy(RoleIdEnum::PROTOCOL_BEAST, "协议巨兽", maxHealth) {
    // 没有出场状态：闸门要等第 1 回合跺地才立起来。
    // 这很重要——闸门层数为 0 时不能转阶段，
    // 否则玩家在第一回合就把它打到 0 额度以下会立刻触发阶段二。
}

void ProtocolBeastRole::rollIntent(BattleField& field, int) {
    // 参数 slot 用不上：它是单挑 Boss，不看站位。

    if (!inSecondPhase) {
        // 第 1 回合：跺地，立起闸门。
        // 这一拍不打人，玩家可以先手铺场。
        if (field.turn == 1) {
            setIntent(
                Intent::buffSelf(BuffTypeEnum::CRASH, CRASH_STACKS));
            return;
        }

        // 兜底判定：如果玩家在跺地之前（也就是第 1 回合）就把它打到了
        // 阈值以下，那时的 onHealthLost 还看不到闸门（gate 是 0），
        // 不会触发。这里补一次，免得它白冲一下才转阶段。
        if (getHealth() <= getBuffStacks(BuffTypeEnum::CRASH)) {
            enterSecondPhase();
            return;
        }

        // 没到阈值就继续冲。
        // attackAndBuff 是「先打伤害，再涨力量」，
        // 所以这一下吃的是上一次攒的力量，和设计稿一致。
        setIntent(Intent::attackAndBuff(PLOW_DAMAGE, BuffTypeEnum::STRENGTH,
                                        PLOW_STRENGTH));
        return;
    }

    // 阶段二：野兽咆哮 → 踩踏 → 碾碎，三拍循环。
    switch (phaseTwoTurn++ % 3) {
        case 0:
            // 野兽咆哮：给玩家上 1 层「昏眩」——下一个回合只能打 1 张牌。
            //
            // 它不造成伤害，但打断的是玩家的节奏：平时一回合铺三张牌，
            // 被压到一张，踩踏和碾碎就只能硬吃。
            //
            // 层数是 1，含义是「持续 1 个回合」；能打几张由
            // Battle::DAZE_CARD_LIMIT 决定，和层数无关。
            setIntent(Intent::debuffPlayers(BuffTypeEnum::DAZE, 1));
            break;
        case 1:
            // 踩踏：纯伤害，不附带状态。
            setIntent(Intent::attack(STOMP_DAMAGE));
            break;
        default:
            // 碾碎：伤害更高，并且继续涨力量。
            // 阶段二的力量只从这一拍来，所以每三回合 +3。
            setIntent(Intent::attackAndBuff(CRUSH_DAMAGE, BuffTypeEnum::STRENGTH,
                                            CRUSH_STRENGTH));
            break;
    }
}

void ProtocolBeastRole::onHealthLost() {
    // 已经进过阶段二就不再判定；死了也不判。
    if (inSecondPhase || !isAlive()) {
        return;
    }

    // 设计稿：额度 ≤ 横冲直撞层数就被击晕并转阶段。
    // gate <= 0 说明闸门还没立起来（第 1 回合跺地之前），不能转。
    const int gate = getBuffStacks(BuffTypeEnum::CRASH);
    if (gate <= 0 || getHealth() > gate) {
        return;
    }

    enterSecondPhase();
}

void ProtocolBeastRole::enterSecondPhase() {
    inSecondPhase = true;
    phaseTwoTurn = 0;

    // 闸门用完就撤，别让玩家以为还有阶段一。
    removeBuff(BuffTypeEnum::CRASH);

    // 设计稿明确要求力量清零：阶段一攒的 +2 全部作废。
    removeBuff(BuffTypeEnum::STRENGTH);

    // 当场被击晕：这一回合它不再行动。
    //
    // 此刻玩家正处在自己的回合，视图每打一张牌就 refresh 一次，
    // 所以意图栏会立刻从「攻击 18 点并给自己上 2 层力量」
    // 变成「眩晕（本回合不行动）」。
    //
    // 如果转阶段恰好发生在它自己出手的时候（比如荆棘反伤打回来），
    // Enemy::takeTurn 末尾的 intent = Intent{} 会把这份眩晕清掉——
    // 那正是对的：它这一回合已经动过了。
    setIntent(Intent::stun());
}

std::string ProtocolBeastRole::getSpritePath() const {
    // shortcut: Boss 立绘还没画，先借「野性解析兽」的图——
    // 它也是四足巨兽的轮廓，凑合能看。换成
    // characters/enemies/noise_overgrowth/ProtocolBeast/portrait.png
    // 之后不用改别的代码。
    return "characters/enemies/noise_overgrowth/FeralParser/portrait.png";
}

const char* ProtocolBeastRole::getAnimationFile() const {
    // 帧动画同理，借解析兽的那一套。
    return "characters/enemies/noise_overgrowth/FeralParser/sheets/"
           "animations.plist";
}
