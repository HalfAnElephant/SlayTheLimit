#pragma once

#include <array>
#include <bitset>

// 按存档位序追加，不能重排。
enum class RelicIdEnum {
    CELL, INDEX, SHELL, AMPLIFIER, LENS, FILTER, SPIKE, CLOCK,
    BUFFER, PATCH, WALLET, PREFETCH, COUNT
};

struct RelicInfo {
    const char* name;
    const char* effect;
    const char* detail;
    int interval = 0;  // 0 仅开局，正数为周期，-1 在胜利结算。

    bool triggersOn(int turn) const {
        if (interval <= 0) return interval == 0 && turn == 1;
        return turn >= 2 && turn % interval == 0;
    }
};

inline constexpr RelicInfo RELICS[] = {
    {"备用电芯", "首回合额外获得 1 算力", "可在首回合多花 1 算力，剩余算力不跨回合保留。"},
    {"索引书签", "首回合额外抽 2 张牌", "首回合通常抽 7 张。手牌上限为 10 张。"},
    {"冷启动盾", "首回合获得 7 缓存", "缓存优先抵消攻击伤害，下回合开始时清空。"},
    {"信号放大器", "战斗开始时获得 1 力量", "本场战斗每段攻击的基础伤害 +1。"},
    {"校准透镜", "战斗开始时获得 1 敏捷", "本场战斗每次获得缓存时，基础数值 +1。"},
    {"净化滤芯", "战斗开始时获得 1 人工制品", "自动抵消下一次负面状态，抵消后消耗 1 层。"},
    {"反射阵列", "战斗开始时获得 2 荆棘", "受到攻击时，每段向攻击者反弹 2 点伤害。"},
    {"三相时钟", "第 3、6、9 等回合开始时额外获得 1 算力", "每隔 3 回合触发一次，进入新战斗重新计数。", 3},
    {"冗余分区", "从第 2 回合起，每回合开始获得 2 缓存", "首回合不触发。每次获得的缓存受敏捷与脆弱影响。", 1},
    {"修复脚本", "每场战斗胜利后恢复 3 额度", "恢复量不会超过额度上限，满额度时不额外储存。", -1},
    {"零钱协议", "每次领取战斗金币时额外获得 8 金币", "普通战斗从 17 增至 25 金币，精英从 32 增至 40。", -1},
    {"预读指针", "每个偶数回合开始时额外抽 1 张牌", "第 2、4、6 等回合触发。手牌上限为 10 张。", 2},
};
static_assert(std::size(RELICS) == static_cast<int>(RelicIdEnum::COUNT));

struct RelicBag {
    std::bitset<std::size(RELICS)> owned;
    bool has(RelicIdEnum id) const { return owned.test(static_cast<int>(id)); }
};
