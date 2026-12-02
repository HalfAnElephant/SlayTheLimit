#include "core/cards/Card.h"

#include <array>
#include <cstddef>

const Card& getCard(CardIdEnum id) {
    static constexpr std::array CARD_CATALOG{
        Card{"Token 投掷", "cards/DeepSeek/token-throw.png", 1,
             CardEffectEnum::DAMAGE, 6},
        Card{"分析与防御", "cards/DeepSeek/analysis-and-defense.png", 1,
             CardEffectEnum::BLOCK, 5},
    };
    return CARD_CATALOG.at(static_cast<std::size_t>(id));
}
