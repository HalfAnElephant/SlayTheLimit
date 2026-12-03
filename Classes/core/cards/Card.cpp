#include "core/cards/Card.h"

#include <array>
#include <cstddef>

const Card& getCard(CardIdEnum id) {
    static constexpr std::array CARD_CATALOG{
        Card{"Token 投掷", "cards/DeepSeek/token-throw.png", 1,
             CardEffectEnum::DAMAGE, 6},
        Card{"分析与防御", "cards/DeepSeek/analysis-and-defense.png", 1,
             CardEffectEnum::BLOCK, 5},
        // 「黏液」：费用 1、无效果、打出后消耗。
        // 之前缺的「消耗」由 CardKeywordEnum::EXHAUST 补上，不再是半成品。
        // shortcut: 复用损坏数据的卡图，等黏液专用立绘就绪后替换。
        Card{"黏液", "cards/status/corrupted-data.png", 1,
             CardEffectEnum::NOTHING, 0, CardKeywordEnum::EXHAUST},
    };
    return CARD_CATALOG.at(static_cast<std::size_t>(id));
}
