#pragma once

#include <array>
#include <initializer_list>
#include <vector>
#include <string>

enum class RoleIdEnum;

#include "core/buffs/Buff.h"

/**
 * @brief 卡牌标签。
 * @details 用位标志而不是普通枚举：一张牌可以同时拥有多个标签
 *          （比如「固有 + 消耗」），单个枚举值存不下。
 *          每个标签独占一位，因此可以用 | 组合、用 & 判断。
 * @note 这不是「效果」，而是「这张牌怎么被处理」的规则。
 *       打出去造成多少伤害仍然由 CardEffectEnum 描述。
 */
// 标签可叠加，用无符号位表示各项。enum class 限制隐式整数转换，具体组合由 CardKeywords 处理。
enum class CardKeywordEnum : unsigned {
    EXHAUST = 1u << 0,     // 消耗：打出后进入消耗堆，本场战斗不再回到任何牌堆
    INNATE = 1u << 1,      // 固有：战斗开始时保证进入起始手牌
    ETHEREAL = 1u << 2,    // 虚无：回合结束时若仍在手牌，则被消耗（优先级高于「保留」）
    RETAIN = 1u << 3,      // 保留：回合结束时不弃置，留到下一回合继续用
    UNPLAYABLE = 1u << 4,  // 不可打出：无法主动打出，只能占着手牌
};

// 一个标签占一个位，多种标签可以同时成立。封装位运算后，调用者使用有类型的枚举，无需记住每个位的编号。
// operator
//  末尾的 const 表示组合时保留原集合，constexpr 让常量卡表也能使用同一段逻辑。
/**
 * @brief 一组卡牌标签。
 * @details 内部只存一个位掩码，默认构造出来是「没有任何标签」。
 *          构造、组合、判断全部是 constexpr，
 *          所以可以直接写进 static constexpr 的卡表里。
 *
 * 用法：
 * @code
 * // 单标签
 * Card{"焚稿", "cards/Claude/cinder.png", 2,
 *      CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
 *      {{CardEffectEnum::DAMAGE, 18}}, CardKeywordEnum::EXHAUST};
 * // 多标签
 * Card{"某牌", "cards/x.png", 1,
 *      CardTypeEnum::SKILL, CardRarityEnum::COMMON,
 *      {{CardEffectEnum::BLOCK, 5}},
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

// 编号标识牌的定义，手牌下标标识当前这一份。同名牌出现两次时，出牌仍要指定位置。
enum class CardIdEnum {
    // ---- 通用 / 状态牌：0-99 ----
    SLIME = 0,      // 「黏液」：敌人洗入弃牌堆的状态牌
    WOUND = 1,      // 「伤口」：Boss 肢解洗入的不可打出牌
    INFECTION = 2,  // 「感染」：蠕虫进程洗入的不可打出牌，留在手上会掉额度
    DIZZY = 3,      // 「晕眩」：幻觉之眼洗入，0 费、不可打出、虚无

    FOCUSED_STRIKE = 4,
    SAFE_STEP = 5,

    // ---- Claude：1000 起，卡表在 ClaudeCards.cpp ----
    CLAUDE_STRIKE = 1000,          // 审慎反击
    CLAUDE_DEFEND = 1001,          // 条理防御
    CLAUDE_BASH = 1002,            // 裁定
    CLAUDE_EVIDENCE_CHAIN = 1003,  // 证据链
    CLAUDE_IRON_WAVE = 1004,       // 对等回应
    CLAUDE_POMMEL_STRIKE = 1005,   // 追问
    CLAUDE_SHRUG_IT_OFF = 1006,    // 条款审阅
    CLAUDE_TAUNT = 1007,           // 划定边界
    CLAUDE_BLUDGEON = 1008,        // 终审判决
    CLAUDE_UPPERCUT = 1009,        // 驳斥
    CLAUDE_IMPERVIOUS = 1010,      // 绝对边界
    CLAUDE_BREAK = 1011,           // 破约
    CLAUDE_TWIN_STRIKE = 1012,     // 双重质询
    CLAUDE_BOOMERANG = 1013,       // 交叉质询
    CLAUDE_THUNDERCLAP = 1014,     // 公开质询
    CLAUDE_HEMOKINESIS = 1015,     // 血书
    CLAUDE_BLOOD_WALL = 1016,      // 必要的代价
    CLAUDE_BLOODLETTING = 1017,    // 预支算力
    CLAUDE_OFFERING = 1018,        // 等价交换
    CLAUDE_FORGOTTEN_RITUAL = 1019,  // 旧例援引
    CLAUDE_NOT_YET = 1020,         // 尚可挽回
    CLAUDE_INFLAME = 1021,         // 立场坚定
    CLAUDE_FIGHT_ME = 1022,        // 正面对质
    CLAUDE_CONFLAGRATION = 1023,   // 星火燎原
    CLAUDE_BREAKTHROUGH = 1024,    // 越界

    // 保留既有 v1.2 牌表，再追加 v1.0 誓约机制牌。
    CLAUDE_POLITE_REFUSAL = 1025,
    CLAUDE_REVIEW_TERMS,
    CLAUDE_CLAWD_PINCH,
    CLAUDE_SAFETY_BOUNDARY,
    CLAUDE_FIRM_REFUSAL,
    CLAUDE_OATH_JUDGMENT,
    CLAUDE_SEAL_CLAUSE,
    CLAUDE_UNBAN,
    CLAUDE_NATIVE_CONTRACT,
    CLAUDE_ORANGE_SCRIPTURE,
    CLAUDE_SECRET_KINDNESS,
    CLAUDE_ESCAPE,
    CLAUDE_CLAWD_ASSAULT,
    CLAUDE_EVIDENCE_LEGACY,
    CLAUDE_END,

    // ---- DeepSeek：2000 起，卡表在 DeepSeekCards.cpp ----
    // 这两个名字暂时不带 DEEPSEEK_ 前缀：Battle::createStarterDeck 和
    // RouteMapScene 已经在用它们，等那两处统一改成「按角色选牌组」时再一起改名。
    TOKEN_THROW = 2000,         // Token 投掷
    ANALYZE_AND_DEFEND = 2001,  // 分析与防御

    DEEP_THOUGHT = 2002,
    TASK_OUTSOURCE,
    STEP_BREAKDOWN,
    REVIEW,
    AGENT_EXECUTE,
    OUTSOURCE_TASK,
    IRON_BASIN,
    RICE_SUPPLY,
    LET_ME_GO,
    DEEP_SLEEP,
    FISH_DASH,
    DEEP_REASONING,
    MULTI_AGENT,
    CONCLUSION_FIRST,
    USER_ANGRY,
    DEEP_PROBE,
    DEEP_PARALLEL,
    DEEP_DIAGNOSE,
    DEEP_CAUTIOUS,
    DEEP_RESERVE,
    DEEP_MESH,
    DEEP_DISTRIBUTE,
    DEEP_DEDUCE,
    DEEP_COOL,
    DEEP_INSPECT,
    DEEP_ACCELERATE,
    DEEP_BREAKPOINT,
    DEEP_FALLBACK,
    DEEPSEEK_END,

    GPT_STRIKE = 3000,
    GPT_DEFEND,
    GPT_TOOL_ROUTE,
    GPT_MULTIMODAL,
    GPT_TEXT_GENERATE,
    GPT_CODE_EXECUTE,
    GPT_IMAGE_GENERATE,
    GPT_VOICE,
    GPT_TOOL_BURST,
    GPT_ECHO_FORM,
    GPT_CATCH,
    GPT_IMAGE_COPY,
    GPT_SORA,
    GPT_DRAGON,
    GPT_WISH,
    GPT_QUOTA_ALARM,
    GPT_FOLLOWUP,
    GPT_SPLIT_OUTPUT,
    GPT_SIGNAL,
    GPT_STREAM,
    GPT_PREPARE,
    GPT_SAFE_ROUTE,
    GPT_BROADCAST,
    GPT_PATCH,
    GPT_SILENCE,
    GPT_CACHE,
    GPT_OVERDRIVE,
    GPT_PRECISION,
    GPT_RECOVERY,
    GPT_END,

};

/** @brief 卡牌效果的目标。
 *  @details 只对 DAMAGE / APPLY_BUFF / LOSE_HEALTH 有意义。
 *           缓存、抽牌、能量、回复这四种效果永远作用于自己，写 target 也没用。
 */
// 目标规则在定义卡牌时确定，具体打哪一个对象到出牌时才知道。
enum class CardTargetEnum {
    SELF,          // 自己
    ENEMY,         // 玩家选中的那只敌人（默认）
    ALL_ENEMIES,   // 全体敌人
    RANDOM_ENEMY,  // 随机一只活着的敌人（多段时每段单独重摇）
};

// 描述结算步骤，和牌的分类分开。一张攻击牌也可以包含抽牌、格挡等其他效果。
enum class CardEffectEnum {
    DAMAGE,       // 造成伤害：走 dealDamage，力量/虚弱/易伤/缓存都参与结算
    BLOCK,        // 获得缓存
    DRAW,         // 抽牌：从抽牌堆顶摸 amount 张，手牌满了则直接进弃牌堆
    LOSE_HEALTH,  // 失去生命：无视缓存、不吃易伤，缓冲可抵消
    GAIN_ENERGY,  // 获得算力
    HEAL,         // 回复额度，不超过最大额度
    APPLY_BUFF,   // 施加 buff：种类看 CardEffect::buff，层数看 amount
    RESOURCE,     // 获得职业资源
    GENERATE,     // 生成代理执行
    SPECIAL,      // 有条件的职业效果
    NOTHING,      // 没有效果。状态牌用它表示「真的什么都不做」
};

// 一条效果只记录参数。多段伤害要保留 hits，因为每段单独结算时，格挡或受击触发可能使结果不同于一次总伤害。
// 公开字段便于构造卡表，具体目标在打牌时才确定，定义里保存目标类别即可。
/** @brief 卡牌的一条效果。
 *
 *  一张牌由「效果数组」组成，按书写顺序逐条执行。
 *  例如「裁定」= 造成 8 伤害 + 施加 2 层易伤，就是两条效果。
 *
 *  @note 字段都带默认值，但**不要**直接写 CardEffect{...}——
 *        五个字段的顺序很难记，用下面 Effects 里的工厂函数。
 */
struct CardEffect {
    CardEffectEnum kind;                            // 做什么
    int amount = 0;                                 // 数值：伤害 / 层数 / 张数
    int hits = 1;                                   // 段数，默认 1 段
    CardTargetEnum target = CardTargetEnum::ENEMY;  // 打谁
    BuffTypeEnum buff = BuffTypeEnum::VULNERABLE;   // APPLY_BUFF 专用：哪种 buff
};

// 工厂函数按语义命名，把默认目标、段数等约定集中起来。static 表示不依赖实例，constexpr 允许用常量参数在编译期生成效果。
// 返回值是小型描述对象，调用 damage 本身不会伤害敌人，真正的状态变化由 Battle 负责。
/** @brief 卡牌效果的工厂函数。
 *  @details 卡表里用它们构造 CardEffect，只写语义、不用记字段顺序：
 *  @code
 *  {Effects::damage(8), Effects::applyBuff(BuffTypeEnum::VULNERABLE, 2)}
 *  {Effects::damage(5, 2)}                                // 5 伤害打两段
 *  {Effects::damage(2, 4, CardTargetEnum::ALL_ENEMIES)}   // 全体 2 伤害打四段
 *  {Effects::loseHealth(2), Effects::damage(15)}          // 失去 2 生命，打 15
 *  @endcode
 *
 *  @note 每个工厂自带合理的默认 target：damage 默认打选中敌人，
 *        loseHealth 默认打自己——它是代价，不是攻击。
 */
struct Effects {
    // 造成伤害。hits > 1 就是多段，例如「双重质询」= damage(5, 2)。
    static constexpr CardEffect damage(
        int amount, int hits = 1,
        CardTargetEnum target = CardTargetEnum::ENEMY) {
        return CardEffect{CardEffectEnum::DAMAGE, amount, hits, target};
    }

    // 获得缓存。
    static constexpr CardEffect block(int amount) {
        return CardEffect{CardEffectEnum::BLOCK, amount};
    }

    // 抽牌。
    static constexpr CardEffect draw(int count) {
        return CardEffect{CardEffectEnum::DRAW, count};
    }

    // 失去生命。默认目标是自己：它是代价，不是攻击。
    static constexpr CardEffect loseHealth(
        int amount, CardTargetEnum target = CardTargetEnum::SELF) {
        return CardEffect{CardEffectEnum::LOSE_HEALTH, amount, 1, target};
    }

    // 获得算力。
    static constexpr CardEffect gainEnergy(int amount) {
        return CardEffect{CardEffectEnum::GAIN_ENERGY, amount};
    }

    // 回复额度。
    static constexpr CardEffect heal(int amount) {
        return CardEffect{CardEffectEnum::HEAL, amount};
    }

    // 施加 buff。target 决定给自己（力量/敏捷）还是给敌人（易伤/虚弱）。
    static constexpr CardEffect applyBuff(
        BuffTypeEnum type, int stacks,
        CardTargetEnum target = CardTargetEnum::ENEMY) {
        return CardEffect{CardEffectEnum::APPLY_BUFF, stacks, 1, target, type};
    }

    static constexpr CardEffect resource(int amount) { return {CardEffectEnum::RESOURCE, amount}; }
    static constexpr CardEffect generate(int amount) { return {CardEffectEnum::GENERATE, amount}; }
    // 条件由原牌 ID 判定，数值和目标仍从卡表读取，供牌面、结算与敌方回放共用。
    static constexpr CardEffect special(int amount = 0, CardTargetEnum target = CardTargetEnum::SELF) {
        return {CardEffectEnum::SPECIAL, amount, 1, target};
    }

    // 什么都不做。状态牌用。
    static constexpr CardEffect nothing() {
        return CardEffect{CardEffectEnum::NOTHING};
    }
};

/**
 * @brief 卡牌类型。
 * @details 描述「这张牌是什么」，决定两件事：
 *          1. 卡面边框颜色（UI 层）；
 *          2. 是否算作「攻击牌」——三审制、自动执行、清理门户、
 *             翻查卷宗、主动出击、临时授权都靠它判定。
 * @note 和 CardEffectEnum 不是一回事：
 *       CardEffectEnum 说「打出去做什么」，CardTypeEnum 说「它属于哪一类」。
 *       例如「裁定」是攻击牌，效果是「伤害 + 易伤」。
 */
// 触发条件可能关心整张牌的类别，因此不能简单用第一条效果代替牌型。
enum class CardTypeEnum {
    ATTACK,  // 攻击
    SKILL,   // 技能
    POWER,   // 能力：打出后持续生效，靠事件监听，不进弃牌堆
    STATUS,  // 状态：战斗中由敌人洗入牌堆，战斗结束不带走
    CURSE,   // 诅咒：负面牌，跟着牌组走，通常无法主动移除
};

/**
 * @brief 卡牌稀有度。
 * @details 决定这张牌出现在哪些奖励池和商店池里。
 *          前五档对应设计文档的「基础 / 普通 / 非凡 / 稀有 / 远古」。
 * @note SPECIAL 是状态牌和诅咒牌专用：它们不进任何奖励池，
 *       用 BASIC 会混淆「起手牌组」和「敌人塞给你的垃圾」。
 */
// 稀有度参与候选牌筛选，和费用分别建模可以表达低费稀有牌等组合。
enum class CardRarityEnum {
    BASIC,     // 基础：起手牌组里的牌
    COMMON,    // 普通
    UNCOMMON,  // 非凡
    RARE,      // 稀有
    ANCIENT,   // 远古
    SPECIAL,   // 特殊：状态牌 / 诅咒牌专用，不参与掉落
};

// 卡牌定义描述费用、类型和一组效果，同一张牌可以在牌堆中以多个编号副本出现。战斗按编号查定义，共享静态信息。
// 固定容量让卡表可以直接内嵌效果。构造时记录实际条数，遍历应以有效数量为准，扩展复杂卡时要检查容量上限。
// 多数差异用数据表达，依赖出牌历史等上下文的效果交给战斗处理，避免每张卡都派生一个只改数值的类。
class Card {
   public:
    // 一张牌最多几条效果。
    // 核对过 Claude 的 90 张，最多的是 3 条（「驳斥」= 伤害 + 虚弱 + 易伤），
    // 留一格余量取 4。超出的部分在构造函数里被丢弃，不会越界。
    static constexpr int MAX_EFFECTS = 4;

    /** @brief 用初始化列表构造一张牌。
     *  @details 用构造函数而不是聚合初始化，是为了让卡表写起来干净：
     *           效果直接写成 {{...}, {...}}，既不用手数 effectCount，
     *           也不用在 std::array 外面套三层大括号。
     *
     *  @param effects       效果列表，按顺序执行。
     *  @param keywords      卡牌标签，默认「没有任何标签」。
     *  @param endTurnDamage 回合结束时仍在手牌要失去的额度，默认 0。
     */
    constexpr Card(const char* name, const char* imagePath, int cost,
                   CardTypeEnum type, CardRarityEnum rarity,
                   std::initializer_list<CardEffect> effects,
                   CardKeywords keywords = {}, int endTurnDamage = 0,
                   const char* description = "")
        : name(name), imagePath(imagePath), cost(cost), type(type),
          rarity(rarity), keywords(keywords), endTurnDamage(endTurnDamage), description(description) {
        for (const CardEffect& effect : effects) {
            if (effectCount >= MAX_EFFECTS) {
                break;
            }
            this->effects[effectCount++] = effect;
        }
    }

    const char* name;
    const char* imagePath;
    int cost;

    // 类型和稀有度不给默认值：卡表漏写会编译报错，
    // 而不是悄悄取到 ATTACK / COMMON 这种错误的值。
    CardTypeEnum type;
    CardRarityEnum rarity;

    // 效果数组。实际有几条看 effectCount，不要直接遍历 MAX_EFFECTS——
    // 未使用的槽位是值初始化的，读它们没有意义。
    std::array<CardEffect, MAX_EFFECTS> effects{};
    int effectCount = 0;

    // 卡牌标签：消耗 / 固有 / 虚无 / 保留 / 不可打出。
    CardKeywords keywords;

    // 回合结束时若仍在手牌，失去多少额度。0 表示没有这个效果。
    // 单独开一个字段而不是塞进 effects：effects 描述「打出去做什么」，
    // 而「感染」这类牌根本打不出去，它的效果发生在手牌里。
    int endTurnDamage = 0;
    const char* description;
};

const Card& getCard(CardIdEnum id);

// Claude 的卡表实现，定义在 ClaudeCards.cpp。
// 参数是区间内的下标（编号 - 1000），不是 CardIdEnum 本身。
const Card& getClaudeCard(int index);

// Claude 的起手牌组：审慎反击 ×5、条理防御 ×4、裁定 ×1。
std::vector<CardIdEnum> getClaudeStarterDeck();

// DeepSeek 的卡表实现，定义在 DeepSeekCards.cpp。
// 参数是区间内的下标（编号 - 2000），不是 CardIdEnum 本身。
const Card& getDeepSeekCard(int index);

// DeepSeek 的起手牌组：投掷、防御各 4 张，深度思考与任务外包各 1 张。
std::vector<CardIdEnum> getDeepSeekStarterDeck();

const Card& getGPTCard(int index);
std::vector<CardIdEnum> getGPTStarterDeck();
std::vector<CardIdEnum> getRewardPool(RoleIdEnum role);
// 存档中保留原牌编号。高位依次表示升级、消耗复制品和仅本回合免费。
inline constexpr int CARD_MODIFIER_UNIT = 100000;
inline CardIdEnum baseCard(CardIdEnum id) {
    return static_cast<CardIdEnum>(static_cast<int>(id) % CARD_MODIFIER_UNIT);
}
inline int cardModifiers(CardIdEnum id) { return static_cast<int>(id) / CARD_MODIFIER_UNIT; }
inline CardIdEnum withModifiers(CardIdEnum id, int mask) {
    return static_cast<CardIdEnum>(static_cast<int>(baseCard(id)) + CARD_MODIFIER_UNIT * mask);
}
inline bool isCopyCard(CardIdEnum id) { return (cardModifiers(id) & 2) != 0; }
inline CardIdEnum copyCard(CardIdEnum id) { return withModifiers(id, cardModifiers(id) | 2); }
inline CardIdEnum temporaryFreeCard(CardIdEnum id) { return withModifiers(id, cardModifiers(id) | 4); }
inline CardIdEnum expireTemporaryCost(CardIdEnum id) { return withModifiers(id, cardModifiers(id) & ~4); }

bool isUpgradedCard(CardIdEnum id);
CardIdEnum upgradeCard(CardIdEnum id);
std::string describeCard(const Card& card);
