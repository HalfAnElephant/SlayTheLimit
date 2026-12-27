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
};

inline constexpr RelicInfo RELICS[] = {
    {"备用电芯", "首回合额外获得 1 算力"},
    {"索引书签", "首回合额外抽 2 张牌"},
    {"冷启动盾", "首回合获得 7 缓存"},
    {"信号放大器", "战斗开始时获得 1 力量"},
    {"校准透镜", "战斗开始时获得 1 敏捷"},
    {"净化滤芯", "战斗开始时获得 1 人工制品"},
    {"反射阵列", "战斗开始时获得 2 荆棘"},
    {"三相时钟", "第 3、6、9 等回合开始时额外获得 1 算力"},
    {"冗余分区", "从第 2 回合起，每回合开始获得 2 缓存"},
    {"修复脚本", "每场战斗胜利后恢复 3 额度"},
    {"零钱协议", "每次领取战斗金币时额外获得 8 金币"},
    {"预读指针", "每个偶数回合开始时额外抽 1 张牌"},
};
static_assert(std::size(RELICS) == static_cast<int>(RelicIdEnum::COUNT));

struct RelicBag {
    std::bitset<std::size(RELICS)> owned;
    bool has(RelicIdEnum id) const { return owned.test(static_cast<int>(id)); }
};
