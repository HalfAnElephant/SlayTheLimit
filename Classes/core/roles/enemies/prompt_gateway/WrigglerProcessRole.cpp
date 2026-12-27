// Classes/core/roles/enemies/prompt_gateway/WrigglerProcessRole.cpp
#include "core/roles/enemies/prompt_gateway/WrigglerProcessRole.h"

WrigglerProcessRole::WrigglerProcessRole(int maxHealth)
    : Enemy(RoleIdEnum::WRIGGLER_PROCESS, "蠕虫进程", maxHealth) {
    // 出场即眩晕。
    //
    // 这只怪只可能被寄生进程死亡时召唤出来，所以「第一回合不行动」
    // 是它自己的固有属性，不需要召唤方额外做什么——写进构造函数就够了。
    //
    // 时机上也刚好对：设完意图之后，中间没有任何地方调 rollIntent，
    // 它会一路保留到敌人阶段被 takeTurn 消耗掉，于是正好跳过一回合。
    // 之后 startTurn 会重新掷意图，它就恢复正常。
    //
    // 反过来说，如果哪天把这只怪直接写进遭遇表，finishSetup 里的
    // startTurn 会立刻用 rollIntent 覆盖掉这个意图，开局并不会眩晕。
    setIntent(Intent::stun());
}

// 布尔相等判断把两种奇偶关系合并。同一回合相邻站位的起手相反，同一站位下一回合也会反转。
void WrigglerProcessRole::rollIntent(BattleField& field, int slot) {
    // 起手由站位决定：1、3 号位（slot 0、2）先咬，2、4 号位（slot 1、3）先扭。
    // 之后每回合翻转一次，所以「这一回合咬不咬」
    //   = (回合奇偶) 异或 (站位奇偶)。
    //
    // 不自己记「上回合出了什么」，是因为计数器存在对象里时，
    // 一旦出现复活、重开或者中途改变站位，就会和战场对不上；
    // 而 turn 和 slot 这两份数据本来就只有战场一个来源。
    const bool startsWithBite = (slot % 2 == 0);
    const bool bite = ((field.turn - 1) % 2 == 0) == startsWithBite;

    if (bite) {
        setIntent(Intent::attack(NASTY_BITE_DAMAGE));
    } else {
        // 洗入 1 张感染，同时自己涨 2 点力量。
        // 这一招不造成伤害，所以玩家挨打的那回合反而是「安全」的，
        // 真正的代价在接下来几个回合的手牌里。
        setIntent(Intent::addCardsAndBuff(CardIdEnum::INFECTION, WRIGGLE_INFECTION,
                                          BuffTypeEnum::STRENGTH,
                                          WRIGGLE_STRENGTH));
    }
}

std::string WrigglerProcessRole::getSpritePath() const {
    return "characters/enemies/prompt_gateway/WrigglerProcess/portrait.png";
}

const char* WrigglerProcessRole::getAnimationFile() const {
    // 有专属帧动画，五套齐全。
    // 静态立绘仍然保留：动画文件缺失时 AnimatedRoleSprite 会退回它。
    return "characters/enemies/prompt_gateway/WrigglerProcess/sheets/"
           "animations.plist";
}
