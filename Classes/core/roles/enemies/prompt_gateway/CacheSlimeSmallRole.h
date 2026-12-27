// Classes/core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.h
// 1121 缓存黏体·小。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_SMALL_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_SMALL_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 随机决定首招，之后交替出手。同一回合的两只小黏体可能使用不同招式。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// getAIState() const 只导出决策所需的历史。restoreAIState 接收只读数据，校验后写回本体，因此恢复函数不能加尾部 const。
/** @brief 1121 缓存黏体·小（Cache Slime S）。
 *
 *  血量低但会污染牌库：
 *    冲撞  3 点伤害
 *    黏液  往弃牌堆洗入 1 张「黏液」
 *
 *  首回合在「冲撞 / 黏液」之间等概率起手，之后两招永久交替。
 *  先手随机意味着同一个遭遇每次打起来节奏都不一样。
 */
class CacheSlimeSmallRole final : public Enemy {
   public:
    // 额度区间 11-15，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 11;
    static constexpr int MAX_MAX_HEALTH = 15;
    static constexpr int TACKLE_DAMAGE = 3;  // 冲撞
    static constexpr int GOOP_CARDS = 1;     // 黏液洗入张数

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit CacheSlimeSmallRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(nextMove)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 1 || state[0] < -1 || state[0] > 1) return false;
        nextMove = static_cast<int>(state[0]);
        return true;
    }

   // nextMove 随个体变化。放在 private 中，外部不能绕过选招和读档逻辑直接改写历史。
   private:
    int nextMove = -1;  // -1 未定；0 冲撞，1 黏液
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_CACHE_SLIME_SMALL_ROLE_H
