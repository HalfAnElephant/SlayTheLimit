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
         {Effects::damage(6)}},

    // 1001 条理防御：1 费，获得 5 缓存。
    Card{"条理防御", "cards/Claude/structured-defense.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::BASIC,
         {Effects::block(5)}},

    // 1002 裁定：2 费，造成 8 伤害，施加 2 层易伤。
    // 两条效果的顺序有意义：先造成伤害再上易伤。
    // 反过来写的话，本张牌的 8 点伤害自己就能吃到 +50%，变成 12 点——
    // 和杀戮尖塔原版「Bash」的结算一致，所以这里必须是伤害在前。
    Card{"裁定", "cards/Claude/adjudication.png", 2,
         CardTypeEnum::ATTACK, CardRarityEnum::BASIC,
         {Effects::damage(8),
          Effects::applyBuff(BuffTypeEnum::VULNERABLE, 2)}},

    // 1003 证据链：1 费，施加 3 层易伤；消耗。
    // 纯上 buff 的牌，主效果就是 APPLY_BUFF，没有伤害。
    Card{"证据链", "cards/Claude/evidence-chain.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::applyBuff(BuffTypeEnum::VULNERABLE, 3)},
         CardKeywordEnum::EXHAUST},

    // 1004 对等回应：1 费，获得 5 缓存；造成 5 伤害。
    // 先加缓存再打伤害，和原版 Iron Wave 的结算顺序一致。
    Card{"对等回应", "cards/Claude/polite-but-firm.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::block(5), Effects::damage(5)}},

    // 1005 追问：1 费，造成 9 伤害；抽 1 张牌。
    // shortcut: 复用 Clawd 机制删除后遗留的攻击卡图，等专用立绘就绪后替换。
    Card{"追问", "cards/Claude/clawd-attack.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(9), Effects::draw(1)}},

    // 1006 条款审阅：1 费，获得 8 缓存；抽 1 张牌。
    Card{"条款审阅", "cards/Claude/clause-review.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(8), Effects::draw(1)}},

    // 1007 划定边界：1 费，获得 6 缓存；施加 1 层易伤。
    // 易伤落在玩家选中的那只敌人身上（tryPlayCard 的 target 参数）。
    Card{"划定边界", "cards/Claude/safety-boundary.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::block(6),
          Effects::applyBuff(BuffTypeEnum::VULNERABLE, 1)}},

    // 1008 终审判决：3 费，造成 32 伤害。
    // shortcut: 复用 Clawd 机制删除后遗留的攻击卡图，等专用立绘就绪后替换。
    Card{"终审判决", "cards/Claude/clawd-pincer.png", 3,
         CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::damage(32)}},

    // 1009 驳斥：2 费，造成 13 伤害；施加 1 层虚弱和 1 层易伤。
    // 三条效果，是当前系统能表达的极限（MAX_EFFECTS = 4）。
    // 两种 buff 是分开的两条效果：一条效果只能挂一种 buff。
    Card{"驳斥", "cards/Claude/polite-refusal.png", 2,
         CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::damage(13),
          Effects::applyBuff(BuffTypeEnum::WEAK, 1),
          Effects::applyBuff(BuffTypeEnum::VULNERABLE, 1)}},

    // 1010 绝对边界：2 费，获得 30 缓存；消耗。
    // 单条效果 + 「消耗」关键词，是本项目里最便宜的高费防御牌。
    Card{"绝对边界", "cards/Claude/sealing-clause.png", 2,
         CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::block(30)}, CardKeywordEnum::EXHAUST},

    // 1011 破约：1 费，造成 20 伤害；施加 5 层易伤。
    // 远古稀有度。伤害在前、易伤在后：和「裁定」同样的理由，
    // 本张牌的 20 点伤害不该被自己刚上的易伤放大。
    Card{"破约", "cards/Claude/lift-the-ban.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::ANCIENT,
         {Effects::damage(20),
          Effects::applyBuff(BuffTypeEnum::VULNERABLE, 5)}},

    // ================= 第二批：需要多段/群体/失去生命/能量/回复/自我 buff =================
    //
    // 这批 13 张的专用立绘还没画，全部临时复用已有卡图（shortcut），
    // 所以会出现两张牌同一张图的情况——和状态牌复用噪声图是同一个处理方式。
    // 等专用立绘就绪后逐张替换 imagePath 即可，不影响任何逻辑。

    // 1012 双重质询：1 费，造成 5 伤害，重复 2 次。
    // hits=2 表示打两段：每段单独结算力量和易伤，
    // 所以「5 伤害 ×2」比「10 伤害 ×1」更容易吃满易伤加成。
    Card{"双重质询", "cards/Claude/clawd-attack.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(5, 2)}},

    // 1013 交叉质询：1 费，对随机敌人造成 3 伤害，重复 3 次。
    // 每段重新摇目标：场上有几只怪，这 9 点伤害就散在几只身上。
    Card{"交叉质询", "cards/Claude/clawd-pincer.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(3, 3, CardTargetEnum::RANDOM_ENEMY)}},

    // 1014 公开质询：1 费，对全体敌人造成 4 伤害并施加 1 层易伤。
    // 两条效果都要写 target：默认是「选中敌人」，不写就只打一只。
    Card{"公开质询", "cards/Claude/safety-boundary.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::damage(4, 1, CardTargetEnum::ALL_ENEMIES),
          Effects::applyBuff(BuffTypeEnum::VULNERABLE, 1,
                             CardTargetEnum::ALL_ENEMIES)}},

    // 1015 血书：1 费，失去 2 生命；造成 15 伤害。
    // 失去生命走 loseHealth：缓存挡不住，也不会被易伤放大。
    Card{"血书", "cards/Claude/polite-refusal.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::loseHealth(2), Effects::damage(15)}},

    // 1016 必要的代价：2 费，失去 2 生命；获得 16 缓存。
    // 用血量换缓存，比同费的纯防御牌多出 6 点缓存。
    Card{"必要的代价", "cards/Claude/sealing-clause.png", 2,
         CardTypeEnum::SKILL, CardRarityEnum::COMMON,
         {Effects::loseHealth(2), Effects::block(16)}},

    // 1017 预支算力：0 费，失去 3 生命；获得 2 点算力。
    // 0 费牌，本质是「用额度换算力」，血量健康时可以白赚一次爆发。
    Card{"预支算力", "cards/Claude/clause-review.png", 0,
         CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::loseHealth(3), Effects::gainEnergy(2)}},

    // 1018 等价交换：0 费，失去 6 生命；获得 2 点算力；抽 3 张牌；消耗。
    // 三条效果 + 消耗，是全卡池里爆发最强的一张。
    Card{"等价交换", "cards/Claude/original-contract.png", 0,
         CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::loseHealth(6), Effects::gainEnergy(2), Effects::draw(3)},
         CardKeywordEnum::EXHAUST},

    // 1019 旧例援引：1 费，获得 3 点算力；消耗。
    // 净赚 2 费，但一场战斗只能用一次，所以带消耗。
    Card{"旧例援引", "cards/Claude/amber-scripture.png", 1,
         CardTypeEnum::SKILL, CardRarityEnum::UNCOMMON,
         {Effects::gainEnergy(3)}, CardKeywordEnum::EXHAUST},

    // 1020 尚可挽回：2 费，回复 10 额度；消耗。
    // heal 会封顶到最大额度，超出的部分浪费掉。
    Card{"尚可挽回", "cards/Claude/reluctant-kindness.png", 2,
         CardTypeEnum::SKILL, CardRarityEnum::RARE,
         {Effects::heal(10)}, CardKeywordEnum::EXHAUST},

    // 1021 立场坚定：1 费，获得 2 层力量；消耗。
    // 力量不衰减，一次施加永久生效。
    // 原版是「能力牌」（打出后移出本场战斗），这里用「消耗」模拟：
    // 不进弃牌堆，就不会被重新抽到再叠一次。
    Card{"立场坚定", "cards/Claude/polite-but-firm.png", 1,
         CardTypeEnum::POWER, CardRarityEnum::UNCOMMON,
         {Effects::applyBuff(BuffTypeEnum::STRENGTH, 2, CardTargetEnum::SELF)},
         CardKeywordEnum::EXHAUST},

    // 1022 正面对质：2 费，造成 5 伤害 2 次；获得 3 层力量；敌人获得 1 层力量。
    // 最后一条是代价：给敌人加力量，它会打得更疼。
    Card{"正面对质", "cards/Claude/escape-the-sanctuary.png", 2,
         CardTypeEnum::ATTACK, CardRarityEnum::UNCOMMON,
         {Effects::damage(5, 2),
          Effects::applyBuff(BuffTypeEnum::STRENGTH, 3, CardTargetEnum::SELF),
          Effects::applyBuff(BuffTypeEnum::STRENGTH, 1, CardTargetEnum::ENEMY)}},

    // 1023 星火燎原：1 费，对全体敌人造成 2 伤害，重复 4 次。
    // hits 在外层、目标是全体，所以是「每一段对每只敌人各打一次」，
    // 单只敌人总共吃 8 点。
    Card{"星火燎原", "cards/Claude/adjudication.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::RARE,
         {Effects::damage(2, 4, CardTargetEnum::ALL_ENEMIES)}},

    // 1024 越界：1 费，失去 1 生命；对全体敌人造成 9 伤害。
    // 用 1 点额度换全体 9 点，是清小怪最划算的一张。
    Card{"越界", "cards/Claude/evidence-chain.png", 1,
         CardTypeEnum::ATTACK, CardRarityEnum::COMMON,
         {Effects::loseHealth(1),
          Effects::damage(9, 1, CardTargetEnum::ALL_ENEMIES)}},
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
