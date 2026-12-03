#include "core/cards/Card.h"

#include <array>
#include <cstddef>

const Card& getCard(CardIdEnum id) {
    static constexpr std::array CARD_CATALOG{
        Card{"Token 投掷", "cards/DeepSeek/token-throw.png", 1,
             CardEffectEnum::DAMAGE, 6},
        Card{"分析与防御", "cards/DeepSeek/analysis-and-defense.png", 1,
             CardEffectEnum::BLOCK, 5},
        // 「黏液」是半成品：现在只实现了「费用 1、无效果、不消耗」三条。
        // 原版是「消耗」牌，但 Card 还没有消耗/移除的概念；
        // shortcut: 复用损坏数据的卡图，等黏液专用立绘就绪后替换。
        Card{"黏液", "cards/status/corrupted-data.png", 1, CardEffectEnum::NOTHING, 0},
    };
    return CARD_CATALOG.at(static_cast<std::size_t>(id));
}
