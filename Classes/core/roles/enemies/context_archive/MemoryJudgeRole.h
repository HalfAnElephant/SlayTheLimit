// Classes/core/roles/enemies/context_archive/MemoryJudgeRole.h
// 2011 记忆审判官。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_MEMORY_JUDGE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_MEMORY_JUDGE_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 出牌时要区分重复同一张牌和切换卡牌类型，所以重写带卡牌编号与出牌者的 onCardPlayed。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 2011 记忆审判官（Memory Judge）：上下文档案库的精英。
 *
 *  额度 110。三拍循环：封存抽牌堆顶 2 张一回合 → 攻击 14 → 攻击 14。
 *
 *  它盯着玩家出的牌：
 *    每打 2 张技能，自己获得 6 点缓存；
 *    连续使用同一张基础牌会反击 6 点，并按重复次数额外获得 3/6/9/12 缓存；
 *    换牌型会清掉它的缓存。
 *  升级或临时费用变体仍按同一张基础牌判断。
 */
class MemoryJudgeRole final : public Enemy {
   public:
    static constexpr int MAX_HEALTH = 110;
    static constexpr int ATTACK = 14;
    static constexpr int SEAL_CARDS = 2;
    static constexpr int SKILLS_PER_BLOCK = 2;
    static constexpr int SKILL_BLOCK = 6;
    static constexpr int COUNTER_DAMAGE = 6;
    static constexpr int BLOCK_PER_REPEAT = 3;
    static constexpr int MAX_REPEATS = 4;

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit MemoryJudgeRole(int maxHealth = MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 记下玩家出的牌，处理「重复」和「技能计数」。 */
    void onCardPlayed(CardIdEnum card, BasePlayerRole& who) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;

    std::string describeMechanic() const override;

   // phaseTurn、previousType、previousCard、skillCount、repeats 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int phaseTurn = 0;
    int previousType = -1;  // 上一张牌的类型，用来判断「换牌型」
    int previousCard = -1;  // 上一张牌的基础牌，用来判断「重复」
    int skillCount = 0;     // 本回合已打出的技能数
    int repeats = 0;        // 同一张基础牌连续打了几次
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_CONTEXT_ARCHIVE_MEMORY_JUDGE_ROLE_H
