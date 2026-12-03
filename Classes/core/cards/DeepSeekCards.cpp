// Classes/core/cards/DeepSeekCards.cpp
#include "core/cards/Card.h"

#include <array>
#include <cstddef>
#include <vector>

namespace {

// DeepSeek 的卡表，下标 = 编号 - CardIdEnum::TOKEN_THROW。
//
// 维护约定和 ClaudeCards.cpp 完全一致：
//   1. 加一张牌 = 在 Card.h 的 DeepSeek 区间里加一个枚举值，
//      再在这里按同样的顺序加一行 Card{...}；
//   2. 数组长度必须等于 DEEPSEEK_END - TOKEN_THROW，文件末尾有 static_assert 兜底；
//   3. 顺序不能乱：getCard 直接用「编号 - 2000」当下标查这张表。
constexpr std::array DEEPSEEK_CATALOG{
    // 2000 Token 投掷：1 费，造成 6 伤害。
    Card{"Token 投掷", "cards/DeepSeek/token-throw.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {{CardEffectEnum::DAMAGE, 6}}},

    // 2001 分析与防御：1 费，获得 5 缓存。
    Card{"分析与防御", "cards/DeepSeek/analysis-and-defense.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {{CardEffectEnum::BLOCK, 5}}},
};

// 卡表长度必须和枚举区间一致，否则「编号 - 2000」会越界。
static_assert(DEEPSEEK_CATALOG.size() ==
                  static_cast<std::size_t>(CardIdEnum::DEEPSEEK_END) -
                      static_cast<std::size_t>(CardIdEnum::TOKEN_THROW),
              "DEEPSEEK_CATALOG 的行数必须等于 CardIdEnum 的 DeepSeek 区间长度");

}  // namespace

const Card& getDeepSeekCard(int index) {
    // at() 而不是 operator[]：越界会抛异常，方便定位漏写的卡。
    return DEEPSEEK_CATALOG.at(static_cast<std::size_t>(index));
}

std::vector<CardIdEnum> getDeepSeekStarterDeck() {
    // 设计文档表 3 的起手牌组：Token 投掷 ×4、分析与防御 ×4，
    // 另有「灵感坠落」和「深度思考」各 1 张尚未实现
    // （前者需要「推演」资源和多段效果，后者需要「推演」资源，都等效果层）。
    // 所以这里先只返回已实现的 8 张，和 Battle::createStarterDeck 的现状一致。
    std::vector<CardIdEnum> deck;
    deck.insert(deck.end(), 4, CardIdEnum::TOKEN_THROW);
    deck.insert(deck.end(), 4, CardIdEnum::ANALYZE_AND_DEFEND);
    return deck;
}
