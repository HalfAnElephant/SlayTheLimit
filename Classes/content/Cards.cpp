#include "Content.h"

const CardConfig& getCardConfig(const Card& card) {
    static const std::array<CardConfig, 8> cards{{
        {u8"Token 投掷", 1, CardEffect::Attack, 6, 9},
        {u8"分析与防御", 1, CardEffect::Cache, 5, 8},
        {u8"深度思考", 1, CardEffect::Unplayable, 0, 0},
        {u8"任务外包", 1, CardEffect::Unplayable, 0, 0},
        {u8"请求噪声", 0, CardEffect::Unplayable, 0, 0},
        {u8"逐步拆解（联调）", 1, CardEffect::Attack, 7, 9},
        {u8"复核（联调）", 1, CardEffect::Cache, 6, 8},
        {u8"铁盆防御", 1, CardEffect::Cache, 9, 12}
    }};
    return cards.at(card.getDefinitionID());
}
