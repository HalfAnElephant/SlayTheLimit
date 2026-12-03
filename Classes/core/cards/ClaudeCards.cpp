// Classes/core/cards/ClaudeCards.cpp
#include "core/cards/Card.h"

#include <array>
#include <cstddef>
#include <vector>

namespace {

// Claude 的卡表，下标 = 编号 - CardIdEnum::CLAUDE_STRIKE。
//
// 维护约定（很重要，三条规定必须同时满足）：
//   1. 加一张牌 = 在 Card.h 的 Claude 区间里加一个枚举值，
//      再在这里按同样的顺序加一行 Card{...}；
//   2. 数组长度必须等于 CLAUDE_END - CLAUDE_STRIKE，
//      文件末尾的 static_assert 会在编译期兜底；
//   3. 顺序不能乱：getCard 直接用「编号 - 1000」当下标查这张表。
//
// 为什么不做成 std::vector：卡表是常量数据，std::array 可以放进 constexpr，
// 编译期就固化了，运行时不分配内存。
constexpr std::array CLAUDE_CATALOG{
    // 1000 审慎反击：1 费，造成 6 伤害。
    Card{"审慎反击", "cards/Claude/careful-counter.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {{CardEffectEnum::DAMAGE, 6}}},

    // 1001 条理防御：1 费，获得 5 缓存。
    Card{"条理防御", "cards/Claude/structured-defense.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {{CardEffectEnum::BLOCK, 5}}},

    // 1002 裁定：2 费，造成 8 伤害，施加 2 层易伤。
    // 两条效果的顺序有意义：先造成伤害再上易伤。
    // 反过来写的话，本张牌的 8 点伤害自己就能吃到 +50%，变成 12 点——
    // 和杀戮尖塔原版「Bash」的结算一致，所以这里必须是伤害在前。
    Card{"裁定", "cards/Claude/adjudication.png", 2,
         CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {{CardEffectEnum::DAMAGE, 8},
          {CardEffectEnum::APPLY_BUFF, 2, BuffTypeEnum::VULNERABLE}}},

    // 1003 证据链：1 费，施加 3 层易伤；消耗。
    // 纯上 buff 的牌，主效果就是 APPLY_BUFF，没有伤害。
    Card{"证据链", "cards/Claude/evidence-chain.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {{CardEffectEnum::APPLY_BUFF, 3, BuffTypeEnum::VULNERABLE}},
         CardKeywordEnum::EXHAUST},
};

// 卡表长度必须和枚举区间一致，否则「编号 - 1000」会越界。
// 少写一行、多写一行都会在这里编译失败，不会拖到运行时崩溃。
static_assert(CLAUDE_CATALOG.size() ==
                  static_cast<std::size_t>(CardIdEnum::CLAUDE_END) -
                      static_cast<std::size_t>(CardIdEnum::CLAUDE_STRIKE),
              "CLAUDE_CATALOG 的行数必须等于 CardIdEnum 的 Claude 区间长度");

}  // namespace

const Card& getClaudeCard(int index) {
    // at() 而不是 operator[]：越界会抛异常，方便定位漏写的卡。
    return CLAUDE_CATALOG.at(static_cast<std::size_t>(index));
}

std::vector<CardIdEnum> getClaudeStarterDeck() {
    // 起手 10 张：审慎反击 ×5、条理防御 ×4、裁定 ×1。
    // 用 insert 而不是手写 10 个字面量：数量改了只动一个数字。
    std::vector<CardIdEnum> deck;
    deck.insert(deck.end(), 5, CardIdEnum::CLAUDE_STRIKE);
    deck.insert(deck.end(), 4, CardIdEnum::CLAUDE_DEFEND);
    deck.push_back(CardIdEnum::CLAUDE_BASH);
    return deck;
}
