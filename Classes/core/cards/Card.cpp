#include "core/cards/Card.h"
// 按编号查表让手牌只需存编号。查表时先确定编号所属区间，跨职业编号不能直接拿来当某一张局部表的下标。

#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <sstream>
#include "core/roles/BaseRole.h"

const Card& getCard(CardIdEnum id) {
    const int encoded = static_cast<int>(id);
    if (encoded >= CARD_MODIFIER_UNIT) {
        const int flags = cardModifiers(id);
        if (flags > 7) throw std::out_of_range("invalid card modifiers");
        static std::map<int, Card> modified;
        static std::map<int, std::string> modifiedNames;
        const auto found = modified.find(encoded);
        if (found != modified.end()) return found->second;
        Card card = getCard(baseCard(id));
        if (flags & 1) {
            card.name = modifiedNames.emplace(encoded, std::string(card.name) + "+").first->second.c_str();
            if (card.type == CardTypeEnum::STATUS || card.rarity == CardRarityEnum::SPECIAL)
                throw std::out_of_range("card cannot be upgraded");
            bool special = false;
            for (int i = 0; i < card.effectCount; ++i) special |= card.effects[i].kind == CardEffectEnum::SPECIAL;
            if (card.type == CardTypeEnum::POWER || (special && card.cost > 0)) card.cost = std::max(0, card.cost - 1);
            else for (int i = 0; i < card.effectCount; ++i) {
                auto& e = card.effects[i];
                if (e.kind == CardEffectEnum::DAMAGE || e.kind == CardEffectEnum::BLOCK || e.kind == CardEffectEnum::HEAL) e.amount += 3;
                else if (e.kind == CardEffectEnum::APPLY_BUFF || e.kind == CardEffectEnum::RESOURCE ||
                         e.kind == CardEffectEnum::DRAW || e.kind == CardEffectEnum::GENERATE || e.kind == CardEffectEnum::GAIN_ENERGY) ++e.amount;
                else if (e.kind == CardEffectEnum::SPECIAL && baseCard(id) == CardIdEnum::GPT_QUOTA_ALARM) { e.amount += 3; ++e.hits; }
            }
        }
        if ((flags & 1) && card.type != CardTypeEnum::POWER) {
            bool special = false;
            for (int i = 0; i < card.effectCount; ++i) special |= card.effects[i].kind == CardEffectEnum::SPECIAL;
            if (!special) card.description = "";
            else if (baseCard(id) == CardIdEnum::LET_ME_GO) card.description = "抽 3 张，选择弃 1 张，获得 2 推演；消耗。";
            else if (baseCard(id) == CardIdEnum::GPT_QUOTA_ALARM) card.description = "额度低于 30% 时，获得 15 缓存、抽 2 张；消耗。";
        }
        if (flags & 6) card.cost = 0;
        if (flags & 2) card.keywords = card.keywords | CardKeywordEnum::EXHAUST;
        return modified.emplace(encoded, card).first->second;
    }
    static constexpr std::array CARD_CATALOG{
        // 通用 / 状态牌的卡表。下标就是 CardIdEnum 的编号（0-99），
        // 所以这里的顺序必须和枚举里 SLIME / WOUND / INFECTION 的顺序一致。
        // 各角色的专属卡不在这里，见 ClaudeCards.cpp / DeepSeekCards.cpp。
        // 「黏液」：费用 1、抽 1 张、打出后消耗。
        // 它不是纯占位：花 1 点算力换 1 张牌，相当于「用算力买手牌」。
        // 状态牌不进任何奖励池，所以稀有度是 SPECIAL。
        Card{"黏液", "cards/status/slime.png", 1,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {Effects::draw(1)}, CardKeywordEnum::EXHAUST},
        // 「伤口」：0 费、无效果、不可打出。
        // 它和「黏液」的区别正是那个标签：黏液能吃能量、能被消耗掉，
        // 伤口连打都打不出去，只能靠弃牌甩掉，所以更纯粹地占手牌位。
        Card{"伤口", "cards/status/wound.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {Effects::nothing()}, CardKeywordEnum::UNPLAYABLE},
        // 「感染」：0 费、不可打出，回合结束还在手上就掉 3 点额度。
        // 和伤口（纯占位）的区别是它有代价，必须尽快弃掉或消耗掉。
        // 这 3 点走 takeFixedDamage：过格挡，但不会被易伤放大。
        Card{"感染", "cards/status/infection.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {Effects::nothing()}, CardKeywordEnum::UNPLAYABLE, 3},
        // 「晕眩」：0 费、不可打出、虚无。
        // 和「伤口」的区别就在虚无：回合结束时还在手上就直接烧掉，
        // 只烦你这一回合，不会永久占住手牌位。
        // 标签写成 CardKeywords{...} | ...，因为 operator| 是 CardKeywords
        // 的成员函数，两个枚举直接相或不保证能选中它。
        Card{"晕眩", "cards/status/dizzy.png", 0,
             CardTypeEnum::STATUS, CardRarityEnum::SPECIAL,
             {Effects::nothing()},
             CardKeywords{CardKeywordEnum::UNPLAYABLE} |
                 CardKeywordEnum::ETHEREAL},
        Card{"集中打击", "cards/DeepSeek/token-throw.png", 1,
             CardTypeEnum::ATTACK, CardRarityEnum::COMMON, {Effects::damage(9)}},
        Card{"稳步推进", "cards/GPT/careful-handling.png", 1,
             CardTypeEnum::SKILL, CardRarityEnum::COMMON, {Effects::block(6), Effects::draw(1)}},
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

    if (value >= static_cast<int>(CardIdEnum::GPT_STRIKE) && value < static_cast<int>(CardIdEnum::GPT_END))
        return getGPTCard(value - static_cast<int>(CardIdEnum::GPT_STRIKE));
    return CARD_CATALOG.at(static_cast<std::size_t>(value));
}

bool isUpgradedCard(CardIdEnum id) { return (cardModifiers(id) & 1) != 0; }

CardIdEnum upgradeCard(CardIdEnum id) {
    const Card& card = getCard(id);
    if (isUpgradedCard(id) || card.type == CardTypeEnum::STATUS ||
        card.type == CardTypeEnum::CURSE || card.rarity == CardRarityEnum::SPECIAL) return id;
    return withModifiers(id, cardModifiers(id) | 1);
}

std::vector<CardIdEnum> getRewardPool(RoleIdEnum role) {
    int first = role == RoleIdEnum::DEEP_SEEK ? 2000 : role == RoleIdEnum::GPT ? 3000 : 1000;
    int last = role == RoleIdEnum::DEEP_SEEK ? static_cast<int>(CardIdEnum::DEEPSEEK_END) :
               role == RoleIdEnum::GPT ? static_cast<int>(CardIdEnum::GPT_END) : static_cast<int>(CardIdEnum::CLAUDE_END);
    std::vector<CardIdEnum> pool{CardIdEnum::FOCUSED_STRIKE, CardIdEnum::SAFE_STEP};
    for (int i = first; i < last; ++i) {
        const Card& card = getCard(static_cast<CardIdEnum>(i));
        if (card.rarity != CardRarityEnum::BASIC && card.rarity != CardRarityEnum::SPECIAL)
            pool.push_back(static_cast<CardIdEnum>(i));
    }
    return pool;
}

std::string describeCard(const Card& card) {
    if (card.description && *card.description) return card.description;
    std::ostringstream out;
    for (int i = 0; i < card.effectCount; ++i) {
        const auto& e = card.effects[i];
        if (i) out << "；";
        if (e.target == CardTargetEnum::ALL_ENEMIES) out << "全体敌人：";
        if (e.target == CardTargetEnum::RANDOM_ENEMY) out << "随机敌人：";
        switch (e.kind) {
            case CardEffectEnum::DAMAGE: out << "造成 " << e.amount << " 伤害"; if (e.hits > 1) out << " ×" << e.hits; break;
            case CardEffectEnum::BLOCK: out << "获得 " << e.amount << " 缓存"; break;
            case CardEffectEnum::DRAW: out << "抽 " << e.amount << " 张牌"; break;
            case CardEffectEnum::LOSE_HEALTH: out << "流失 " << e.amount << " 额度"; break;
            case CardEffectEnum::GAIN_ENERGY: out << "获得 " << e.amount << " 算力"; break;
            case CardEffectEnum::HEAL: out << "恢复 " << e.amount << " 额度"; break;
            case CardEffectEnum::APPLY_BUFF: out << (e.target == CardTargetEnum::SELF ? "自身" : "施加") << getBuffInfo(e.buff).name << " " << e.amount; break;
            case CardEffectEnum::RESOURCE: {
                const std::string_view art = card.imagePath;
                out << "获得 " << e.amount << (art.starts_with("cards/DeepSeek/") ? " 推演" :
                        art.starts_with("cards/GPT/") ? " 工具调用" : " 誓约");
                break;
            }
            case CardEffectEnum::GENERATE: out << "生成 " << e.amount << " 张代理执行"; break;
            case CardEffectEnum::NOTHING:
                if (card.endTurnDamage) out << "回合末仍在手中时受到 " << card.endTurnDamage << " 固定伤害";
                else out << "无即时效果";
                break;
            case CardEffectEnum::SPECIAL: break;
        }
    }
    if (card.keywords.contains(CardKeywordEnum::EXHAUST)) out << "；消耗";
    if (card.keywords.contains(CardKeywordEnum::INNATE)) out << "；固有";
    if (card.keywords.contains(CardKeywordEnum::RETAIN)) out << "；保留";
    if (card.keywords.contains(CardKeywordEnum::ETHEREAL)) out << "；虚无";
    if (card.keywords.contains(CardKeywordEnum::UNPLAYABLE)) out << "；不可打出";
    return out.str();
}
