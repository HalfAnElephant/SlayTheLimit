// Classes/core/roles/enemies/noise_overgrowth/WrigglerProcessRole.cpp
#include "core/roles/enemies/noise_overgrowth/WrigglerProcessRole.h"

WrigglerProcessRole::WrigglerProcessRole(int maxHealth)
    : Enemy(RoleIdEnum::WRIGGLER_PROCESS, "蠕虫进程", maxHealth) {
    // 没有任何常驻被动：这只怪的全部脾气都在出招顺序和「感染」上。
}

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
    // shortcut: 立绘还没画，路径先占好。文件就位后不用改代码。
    return "characters/enemies/noise_overgrowth/WrigglerProcess/portrait.png";
}

const char* WrigglerProcessRole::getAnimationFile() const {
    // 还没有专属帧动画，走静态立绘。
    return "";
}
