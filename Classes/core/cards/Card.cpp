#include "core/cards/Card.h"

#include <array>
#include <cstddef>

const Card& getCard(CardIdEnum id) {
    static constexpr std::array CARD_CATALOG{
        // 通用 / 状态牌的卡表。下标就是 CardIdEnum 的编号（0-99），
        // 所以这里的顺序必须和枚举里 SLIME / WOUND / INFECTION 的顺序一致。
        // 各角色的专属卡不在这里，见 ClaudeCards.cpp / DeepSeekCards.cpp。
        // 「黏液」：费用 1、抽 1 张、打出后消耗。
        // 它不是纯占位：花 1 点算力换 1 张牌，相当于「用算力买手牌」。
        // 状态牌不进任何奖励池，所以稀有度是 SPECIAL。
        // shortcut: 复用损坏数据的卡图，等黏液专用立绘就绪后替换。
        Card{"黏液", "cards/status/corrupted-data.png", 1,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {{CardEffectEnum::DRAW, 1}}, CardKeywordEnum::EXHAUST},
        // 「伤口」：0 费、无效果、不可打出。
        // 它和「黏液」的区别正是那个标签：黏液能吃能量、能被消耗掉，
        // 伤口连打都打不出去，只能靠弃牌甩掉，所以更纯粹地占手牌位。
        // shortcut: 复用噪声卡图，等伤口专用立绘就绪后替换。
        Card{"伤口", "cards/status/noise.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {{CardEffectEnum::NOTHING, 0}}, CardKeywordEnum::UNPLAYABLE},
        // 「感染」：0 费、不可打出，回合结束还在手上就掉 3 点额度。
        // 和伤口（纯占位）的区别是它有代价，必须尽快弃掉或消耗掉。
        // 这 3 点走 takeFixedDamage：过格挡，但不会被易伤放大。
        // shortcut: 复用上下文污染卡图，等感染专用立绘就绪后替换。
        Card{"感染", "cards/status/context-contamination.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {{CardEffectEnum::NOTHING, 0}}, CardKeywordEnum::UNPLAYABLE, 3},
        // 「晕眩」：0 费、不可打出、虚无。
        // 和「伤口」的区别就在虚无：回合结束时还在手上就直接烧掉，
        // 只烦你这一回合，不会永久占住手牌位。
        // 标签写成 CardKeywords{...} | ...，因为 operator| 是 CardKeywords
        // 的成员函数，两个枚举直接相或不保证能选中它。
        // shortcut: 复用噪声卡图，等晕眩专用立绘就绪后替换。
        Card{"晕眩", "cards/status/noise.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {{CardEffectEnum::NOTHING, 0}},
             CardKeywords{CardKeywordEnum::UNPLAYABLE} |
                 CardKeywordEnum::ETHEREAL},
    };

    const int value = static_cast<int>(id);

    // 各角色的卡表放在各自的 .cpp 里，这里按编号区间分派。
    // 区间是硬约定：0-99 通用、1000 Claude、2000 DeepSeek、3000 GPT。
    // 区间的起点就是该角色的第一张牌，所以两个判断都写成「起点 ≤ 编号 < 终点」。
    if (value >= static_cast<int>(CardIdEnum::CLAUDE_STRIKE) &&
        value < static_cast<int>(CardIdEnum::CLAUDE_END)) {
        return getClaudeCard(value - static_cast<int>(CardIdEnum::CLAUDE_STRIKE));
    }

    if (value >= static_cast<int>(CardIdEnum::TOKEN_THROW) &&
        value < static_cast<int>(CardIdEnum::DEEPSEEK_END)) {
        return getDeepSeekCard(value - static_cast<int>(CardIdEnum::TOKEN_THROW));
    }

    return CARD_CATALOG.at(static_cast<std::size_t>(value));
}
