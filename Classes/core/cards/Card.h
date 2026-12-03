#pragma once

/**
 * @brief 卡牌标签。
 * @details 用位标志而不是普通枚举：一张牌可以同时拥有多个标签
 *          （比如「固有 + 消耗」），单个枚举值存不下。
 *          每个标签独占一位，因此可以用 | 组合、用 & 判断。
 * @note 这不是「效果」，而是「这张牌怎么被处理」的规则。
 *       打出去造成多少伤害仍然由 CardEffectEnum 描述。
 */
enum class CardKeywordEnum : unsigned {
    EXHAUST = 1u << 0,     // 消耗：打出后进入消耗堆，本场战斗不再回到任何牌堆
    INNATE = 1u << 1,      // 固有：战斗开始时保证进入起始手牌
    ETHEREAL = 1u << 2,    // 虚无：回合结束时若仍在手牌，则被消耗（优先级高于「保留」）
    RETAIN = 1u << 3,      // 保留：回合结束时不弃置，留到下一回合继续用
    UNPLAYABLE = 1u << 4,  // 不可打出：无法主动打出，只能占着手牌
};

/**
 * @brief 一组卡牌标签。
 * @details 内部只存一个位掩码，默认构造出来是「没有任何标签」。
 *          构造、组合、判断全部是 constexpr，
 *          所以可以直接写进 static constexpr 的卡表里。
 *
 * 用法：
 * @code
 * // 单标签
 * Card{"焚稿", "...", 2, CardEffectEnum::DAMAGE, 18, CardKeywordEnum::EXHAUST};
 * // 多标签
 * Card{"某牌", "...", 1, CardEffectEnum::BLOCK, 5,
 *      CardKeywords{CardKeywordEnum::INNATE} | CardKeywordEnum::EXHAUST};
 * // 判断
 * if (card.keywords.contains(CardKeywordEnum::EXHAUST)) { ... }
 * @endcode
 */
class CardKeywords {
   public:
    // 默认构造：一个标签都没有。现有卡表不写这一项就是这种状态。
    constexpr CardKeywords() = default;

    // 允许从单个标签隐式构造，卡表里直接写一个枚举值就行，不用包一层。
    constexpr CardKeywords(CardKeywordEnum keyword)
        : bits(static_cast<unsigned>(keyword)) {}

    // 组合标签：a | b 得到「同时含 a 和 b」的一组标签。
    constexpr CardKeywords operator|(CardKeywordEnum keyword) const {
        CardKeywords result = *this;
        result.bits |= static_cast<unsigned>(keyword);
        return result;
    }

    // 判断是否含有某个标签。不修改自身，const。
    constexpr bool contains(CardKeywordEnum keyword) const {
        return (bits & static_cast<unsigned>(keyword)) != 0;
    }

   private:
    // 每个 bit 对应 CardKeywordEnum 里的一个标签，未使用的位恒为 0。
    unsigned bits = 0;
};

enum class CardIdEnum {
    TOKEN_THROW,
    ANALYZE_AND_DEFEND,
    SLIME,  // 「黏液」：敌人洗入弃牌堆的状态牌
};

enum class CardEffectEnum {
    DAMAGE,
    BLOCK,
    NOTHING,  // 没有效果，目前只有「黏液」用
};

class Card {
   public:
    const char* name;
    const char* imagePath;
    int cost;
    CardEffectEnum effect;
    int amount;

    // 卡牌标签：消耗 / 固有 / 虚无 / 保留 / 不可打出。
    // 放在最后且带默认构造，现有卡表不写这一项也能照常编译。
    CardKeywords keywords;
};

const Card& getCard(CardIdEnum id);
