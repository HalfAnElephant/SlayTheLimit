#include "core/cards/Card.h"
#include <array>

namespace {
constexpr std::array CATALOG{
    Card{"Token 投掷", "cards/DeepSeek/token-throw.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {Effects::damage(6)}, {}, 0, ""},
    Card{"分析与防御", "cards/DeepSeek/analysis-and-defense.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::block(5)}, {}, 0, ""},
    Card{"深度思考", "cards/DeepSeek/deep-thinking.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::resource(2)}, {}, 0, "获得 2 层推演。"},
    Card{"任务外包", "cards/DeepSeek/task-outsourcing.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::generate(1)}, {}, 0, "生成 1 张代理执行。"},
    Card{"逐步拆解", "cards/DeepSeek/step-by-step-breakdown.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::special(7, CardTargetEnum::ENEMY)}, {}, 0, "造成 7 点伤害；推演不少于 3 时额外造成 4 点。"},
    Card{"复核", "cards/DeepSeek/double-check.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(6), Effects::resource(1)}, {}, 0, "获得 6 缓存、1 推演。"},
    Card{"代理执行", "cards/DeepSeek/agent-execution.png", 0, CardTypeEnum::SKILL, CardRarityEnum::SPECIAL,
         {Effects::special(4, CardTargetEnum::ENEMY)}, CardKeywordEnum::EXHAUST, 0, "选择造成 4 点伤害或获得 4 缓存；消耗。"},
    Card{"外包任务", "cards/DeepSeek/outsource-tasks.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::generate(2)}, {}, 0, "生成 2 张代理执行。"},
    Card{"铁盆防御", "cards/DeepSeek/iron-basin-defense.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(9)}, {}, 0, ""},
    Card{"白米饭补给", "cards/DeepSeek/rice-supply.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::block(8), Effects::special()}, {}, 0, "获得 8 缓存；此前已打出至少 3 张牌时获得 1 推演。"},
    Card{"Let Me Go", "cards/DeepSeek/let-me-go.png", 0, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::draw(2), Effects::special(), Effects::resource(1)}, CardKeywordEnum::EXHAUST, 0, "抽 2 张，选择弃 1 张，获得 1 推演；消耗。"},
    Card{"DeepSleep", "cards/DeepSeek/deep-sleep.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::special(3)}, CardKeywordEnum::EXHAUST, 0, "回合结束时每剩余 1 算力获得 3 缓存；消耗。"},
    Card{"大肥鱼冲刺", "cards/DeepSeek/big-fish-dash.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::special(10, CardTargetEnum::ALL_ENEMIES)}, {}, 0, "对全体造成 10 伤害；足够时消耗 3 推演，额外造成 6 点。"},
    Card{"深度推理", "cards/DeepSeek/deep-reasoning.png", 2, CardTypeEnum::POWER, CardRarityEnum::RARE,
         {Effects::nothing()}, {}, 0, "每回合第一张技能额外获得 1 推演。"},
    Card{"多智能体协作", "cards/DeepSeek/multi-agent-collaboration.png", 2, CardTypeEnum::POWER, CardRarityEnum::RARE,
         {Effects::nothing()}, {}, 0, "每回合第一张代理执行：抽 1 张、获得 3 缓存。"},
    Card{"结论先行", "cards/DeepSeek/conclusion-first.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::RARE,
         {Effects::special(14, CardTargetEnum::ENEMY)}, {}, 0, "造成 14 伤害；消耗至多 5 推演，每层额外 3 点。"},
    Card{"用户彻底怒了", "cards/DeepSeek/user-is-furious.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::RARE,
         {Effects::special(16, CardTargetEnum::ENEMY)}, {}, 0, "造成 16 伤害；目标易伤时额外 8 点。"},
};
static_assert(CATALOG.size() == static_cast<int>(CardIdEnum::DEEPSEEK_END) - static_cast<int>(CardIdEnum::TOKEN_THROW));
}

const Card& getDeepSeekCard(int index) { return CATALOG.at(index); }

std::vector<CardIdEnum> getDeepSeekStarterDeck() {
    std::vector<CardIdEnum> deck;
    deck.insert(deck.end(), 4, CardIdEnum::TOKEN_THROW);
    deck.insert(deck.end(), 4, CardIdEnum::ANALYZE_AND_DEFEND);
    deck.insert(deck.end(), 1, CardIdEnum::DEEP_THOUGHT);
    deck.insert(deck.end(), 1, CardIdEnum::TASK_OUTSOURCE);
    return deck;
}
