#pragma once

enum CardID {
    TokenThrow,        // Token 投掷, 攻击, 1算力, 造成 6 点伤害, 升级后伤害 9
    AnalyzeAndDefend,  // 分析与防御, 技能, 1 算力, 获得 5 点缓存, 升级后缓存 8
    DeepThought,       // 深度思考, 技能, 1 算力, 获得 2 层推演, 升级后推演 3 层
    DelegateTask,      // 任务外包, 技能, 1 算力, 将 1 张代理执行加入手牌,
                       // 升级后费用 0
    RequestNoise,      // 请求噪声, 状态, 无法打出, 回合结束进入弃牌堆
    BreakDown,  // 逐步拆解, 攻击, 1 算力, 造成 7 点伤害, 推演至少 3 层时伤害加
                // 4, 升级后基础伤害 9
    Review,     // 复核, 技能, 1 算力, 获得 6 点缓存和 1 层推演, 升级后缓存 8
    IronBasin   // 铁盆防御, 技能, 1 算力, 获得 9 点缓存, 升级后缓存 12
};

/** @brief 表示一张卡牌实例，记录共享定义的标识和该张牌的升级状态。 */
class Card {
   public:
    explicit Card(CardID definitionId, bool upgraded = false)
        : definitionId(definitionId), upgraded(upgraded) {}

    CardID getDefinitionID() const { return definitionId; }
    bool isUpgraded() const { return upgraded; }

   private:
    CardID definitionId;
    bool upgraded;
};
