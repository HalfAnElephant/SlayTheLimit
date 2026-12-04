// Classes/core/roles/enemies/noise_overgrowth/LegacyColossusRole.cpp
#include "core/roles/enemies/noise_overgrowth/LegacyColossusRole.h"

LegacyColossusRole::LegacyColossusRole(int maxHealth)
    : Enemy(RoleIdEnum::LEGACY_COLOSSUS, "遗留巨像", maxHealth) {
    // 没有出场状态：它的全部脾气都在三回合的开场里。
    //
    // 「缓慢」也不在这里挂：它每一回合都要从 0 重新累计，
    // 由 rollIntent 负责开局归零、onCardPlayed 负责加层。
    // 构造时挂一个 0 层的 buff 没有意义——0 层的 buff 会被 decayBuffs 回收。
}

void LegacyColossusRole::rollIntent(BattleField& field, int) {
    // 新回合，缓慢从 0 重新累计。
    //
    // 为什么是 removeBuff 而不是「把层数设成 0」：
    // 层数为 0 的 buff 会在下一轮 decayBuffs 里被回收，
    // 而且显示上「缓慢 0」也不该出现——没有加成就不该有图标。
    // 等玩家打出第一张牌，onCardPlayed 会重新挂上。
    removeBuff(BuffTypeEnum::SLOW);

    // 用战场的回合数，而不是自己记计数器。
    // 战场是回合数的唯一来源，这样即使以后出现复活、重开，
    // 招式进度也不会和战场对不上。
    //
    // 参数 slot 用不上：它不看站位，开场是固定的三拍。
    if (field.turn == 1) {
        // 第 1 回合沉睡：整回合不行动。
        // 走的是和眩晕相同的执行分支，只是意图栏显示「沉睡」。
        setIntent(Intent::sleep());
        return;
    }

    if (field.turn == 2) {
        // 第 2 回合苏醒：一次性涨 10 点力量。
        // 这 10 点会一直留着，所以后面每一刀斩击都是 13 + 10 = 23。
        setIntent(Intent::buffSelf(BuffTypeEnum::STRENGTH, AWAKEN_STRENGTH));
        return;
    }

    // 第 3 回合起：每回合斩击。
    // 这里只写基础伤害，力量由 modifyOutgoingDamage 在结算时加上去，
    // 不要在意图里自己算——否则力量涨了两次就会算两遍。
    setIntent(Intent::attack(SLASH_DAMAGE));
}

void LegacyColossusRole::onCardPlayed() {
    // 打一张牌叠 10 层 = 受到的攻击伤害 +10%。
    //
    // 层数直接存百分比，而不是「打了几张」：
    // 这样状态栏显示的「缓慢 30」就是 +30%，不用再乘一次 10，
    // 少一层换算就少一处算错的机会。
    addBuff(BuffTypeEnum::SLOW, SLOW_PERCENT_PER_CARD);
}

int LegacyColossusRole::modifyIncomingDamage(int amount) const {
    // 第一步：先让基类把易伤算掉（+50%）。
    // 用显式限定调基类，避免虚函数自己调自己。
    const int vulnerable = BaseRole::modifyIncomingDamage(amount);

    // 第二步：再乘缓慢。缓慢的层数就是百分点，所以是 100 + 层数。
    //
    // 这里是相乘不是相加：易伤 1.5 × 缓慢 1.2 = 1.8。
    // 设计稿把两者当成两种独立的放大，叠在一起就该叠乘。
    const int percent = 100 + getBuffStacks(BuffTypeEnum::SLOW);
    return vulnerable * percent / 100;
}

std::string LegacyColossusRole::getSpritePath() const {
    // shortcut: 巨像的立绘还没画，先借同章精英「清道夫壮汉」的图。
    // 换成 characters/enemies/noise_overgrowth/LegacyColossus/portrait.png
    // 之后不用改别的代码。
    return "characters/enemies/noise_overgrowth/ScraperBrute/portrait.png";
}

const char* LegacyColossusRole::getAnimationFile() const {
    // 帧动画同理：借壮汉的那一套，等专用素材就位再换路径。
    return "characters/enemies/noise_overgrowth/ScraperBrute/sheets/"
           "animations.plist";
}
