// Classes/core/roles/enemies/noise_overgrowth/ParasiteProcessRole.cpp
#include "core/roles/enemies/noise_overgrowth/ParasiteProcessRole.h"

ParasiteProcessRole::ParasiteProcessRole(int maxHealth)
    : Enemy(RoleIdEnum::PARASITE_PROCESS, "寄生进程", maxHealth) {
    // 亡语：它死透了，体内那条虫子才爬出来。
    //
    // 只声明、不执行——真正的召唤由 BattleField::resolveDeaths 在
    // 安全的时机统一结算。声明点（这里）离掉血的最内层太远，
    // 也不该知道战场现在长什么样。
    setDeathSummon(MonsterIdEnum::WRIGGLER_PROCESS);
}

void ParasiteProcessRole::rollIntent(BattleField& field, int) {
    // 参数 slot 用不上：它是单挑精英，不看站位。

    // 感染 ↔ 甩动 交替，第 1 回合先感染。
    // 用战场回合数的奇偶，和巡检猛禽那类固定循环的写法一致。
    if (field.turn % 2 == 1) {
        // 感染：往弃牌堆塞 3 张「感染」。
        //
        // 代价不在当回合，而在接下来几回合的手牌里：
        // 那张牌打不出去、只能靠弃牌甩掉，回合结束还在手上就掉 3 点额度。
        // 也就是说玩家越拖，这条虫子就越"划算"。
        setIntent(Intent::addCards(CardIdEnum::INFECTION, INFECT_CARDS));
        return;
    }

    // 甩动：4 段各 4 点。
    // 必须是 attackMulti 而不是 attack(16)：分段决定格挡怎么吃，
    // 8 点格挡能挡住两段，但挡不住一次 16 点。
    setIntent(Intent::attackMulti(FLING_DAMAGE, FLING_HITS));
}

std::string ParasiteProcessRole::getSpritePath() const {
    // shortcut: 立绘还没画，先借它死后召唤出来的「蠕虫进程」的图——
    // 两者本来就是一体的，看上去不违和。换成
    // characters/enemies/noise_overgrowth/ParasiteProcess/portrait.png
    // 之后不用改别的代码。
    return "characters/enemies/noise_overgrowth/WrigglerProcess/portrait.png";
}

const char* ParasiteProcessRole::getAnimationFile() const {
    // 帧动画同理，借蠕虫的那一套。
    return "characters/enemies/noise_overgrowth/WrigglerProcess/sheets/"
           "animations.plist";
}
