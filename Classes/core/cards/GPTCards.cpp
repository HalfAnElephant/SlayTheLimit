#include "core/cards/Card.h"
// 工具路由同时产生资源和抽牌，说明一张牌可以组合多个效果。constexpr 固定共享定义，实际工具调用数则跟随当前战斗变化。
#include <array>

namespace {
constexpr std::array CATALOG{
    Card{"快速回应", "cards/GPT/quick-response.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {Effects::damage(6)}, {}, 0, ""},
    Card{"稳妥处理", "cards/GPT/careful-handling.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::block(5)}, {}, 0, ""},
    Card{"工具路由", "cards/GPT/tool-routing.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::resource(1), Effects::draw(1)}, {}, 0, "获得 1 工具调用，抽 1 张。"},
    Card{"多模态适配", "cards/GPT/multimodal-adaptation.png", 1, CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::resource(2)}, {}, 0, "获得 2 工具调用。"},
    Card{"文本生成", "cards/GPT/text-generation.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::draw(2), Effects::special()}, {}, 0, "抽 2 张；此前使用过攻击时获得 1 工具调用。"},
    Card{"代码执行", "cards/GPT/code-execution.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::special(8, CardTargetEnum::ENEMY)}, {}, 0, "造成 8 伤害；此前使用过技能时额外 4 点。"},
    Card{"图像生成", "cards/GPT/image-generation.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(8), Effects::special()}, {}, 0, "获得 8 缓存。生成另一张本职业普通技能，本回合 0 费。"},
    Card{"语音通道", "cards/GPT/voice-channel.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(6), Effects::draw(1)}, {}, 0, ""},
    Card{"工具链爆发", "cards/GPT/toolchain-burst.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::special(5, CardTargetEnum::ALL_ENEMIES)}, {}, 0, "消耗至多 3 工具调用，每层对全体造成 5 伤害。"},
    Card{"回响形态", "cards/GPT/echo-form.png", 2, CardTypeEnum::POWER, CardRarityEnum::UNCOMMON,
         {Effects::nothing()}, {}, 0, "每回合首张牌若非能力，重复其效果。"},
    Card{"稳稳地接住你", "cards/GPT/steady-catch.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::block(10), Effects::special()}, {}, 0, "获得 10 缓存；额度低于一半时获得 1 缓冲。"},
    Card{"GPT Image", "cards/GPT/gpt-image.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::special()}, {}, 0, "选择手牌技能，生成一张 0 费、消耗的复制品。"},
    Card{"Sora 旧模块", "cards/GPT/sora-legacy-module.png", 2, CardTypeEnum::POWER, CardRarityEnum::UNCOMMON,
         {Effects::nothing()}, {}, 0, "每回合打出第 3 张牌时对全体造成 6 伤害，最多一次。"},
    Card{"龙形展开", "cards/GPT/dragon-unfolding.png", 2, CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::applyBuff(BuffTypeEnum::STRENGTH, 2, CardTargetEnum::SELF), Effects::applyBuff(BuffTypeEnum::BUFFER, 1, CardTargetEnum::SELF)}, {}, 0, ""},
    Card{"许愿机", "cards/GPT/wish-machine.png", 3, CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::special(0, CardTargetEnum::ENEMY)}, {}, 0, "从 3 张本职业随机牌中选 1 张，免费打出并消耗。"},
    Card{"额度警报", "cards/GPT/quota-alarm.png", 0, CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::special(12)}, CardKeywordEnum::EXHAUST, 0, "额度低于 30% 时，获得 12 缓存、抽 1 张；消耗。"},
    Card{"追踪回应", "cards/GPT/quick-response.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(5), Effects::draw(1)}, {}},
    Card{"分段输出", "cards/GPT/code-execution.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(3, 3)}, {}},
    Card{"信号标注", "cards/GPT/text-generation.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(4), Effects::applyBuff(BuffTypeEnum::VULNERABLE, 2)}, {}},
    Card{"流式缓冲", "cards/GPT/voice-channel.png", 1, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(4), Effects::draw(2)}, {}},
    Card{"预备调用", "cards/GPT/tool-routing.png", 0, CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::resource(1)}, {}},
    Card{"安全路由", "cards/GPT/careful-handling.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::block(7), Effects::resource(1)}, {}},
    Card{"广播响应", "cards/GPT/toolchain-burst.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::damage(10, 1, CardTargetEnum::ALL_ENEMIES)}, {}},
    Card{"修补输出", "cards/GPT/gpt-image.png", 1, CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::damage(7), Effects::block(5)}, {}},
    Card{"降噪通道", "cards/GPT/multimodal-adaptation.png", 1, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::applyBuff(BuffTypeEnum::WEAK, 1, CardTargetEnum::ALL_ENEMIES), Effects::draw(1)}, {}},
    Card{"多模态缓存", "cards/GPT/image-generation.png", 2, CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::block(11), Effects::resource(2)}, {}},
    Card{"工具超频", "cards/GPT/dragon-unfolding.png", 0, CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::gainEnergy(2), Effects::draw(1)}, CardKeywordEnum::EXHAUST},
    Card{"精准执行", "cards/GPT/wish-machine.png", 2, CardTypeEnum::ATTACK, CardRarityEnum::RARE,
         {Effects::damage(18), Effects::draw(1)}, {}},
    Card{"可靠恢复", "cards/GPT/steady-catch.png", 1, CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::block(9), Effects::applyBuff(BuffTypeEnum::ARTIFACT, 1, CardTargetEnum::SELF)}, CardKeywordEnum::EXHAUST},
};
static_assert(CATALOG.size() == static_cast<int>(CardIdEnum::GPT_END) - static_cast<int>(CardIdEnum::GPT_STRIKE));
}

const Card& getGPTCard(int index) { return CATALOG.at(index); }

std::vector<CardIdEnum> getGPTStarterDeck() {
    std::vector<CardIdEnum> deck;
    deck.insert(deck.end(), 4, CardIdEnum::GPT_STRIKE);
    deck.insert(deck.end(), 4, CardIdEnum::GPT_DEFEND);
    deck.insert(deck.end(), 1, CardIdEnum::GPT_TOOL_ROUTE);
    deck.insert(deck.end(), 1, CardIdEnum::GPT_MULTIMODAL);
    return deck;
}
