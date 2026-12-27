// Classes/core/roles/enemies/prompt_gateway/KinFollowerRole.h
// 1251 同族信徒。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_FOLLOWER_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_FOLLOWER_ROLE_H

#include "core/roles/enemies/Enemy.h"

// 单击、多段和强化构成三拍节奏，强化结果能延续到下一轮。
// 公有继承 Enemy，战场通过 Enemy& 调用 rollIntent 就能选择本类策略。final 限制继续派生，仍保留虚函数分派。
// 资源查询末尾的 const 允许只读角色提供图像路径。rollIntent 要更新当前意图，若也加 const 就无法覆盖基类的非只读版本。
/** @brief 1251 同族信徒（Kin Follower）。
 *
 *  「同源集群」遭遇里的两只爪牙。它自己只有 58-59 点额度，
 *  但三回合循环里有两次在打人，不打掉就会一直磨玩家的血。
 *
 *  招式是三回合循环：
 *    1. 快斩      5 伤害
 *    2. 回旋镖    2×2 伤害（共 4）
 *    3. 力量之舞  +2 力量
 *
 *  注意「力量之舞」：信徒是会长力量的。玩家如果一直不管它们，
 *  两只信徒的力量会越叠越高，最后变成主要威胁——
 *  这正是这场 Boss 战的设计意图：逼玩家在「清信徒」和「杀神官」之间分配输出。
 *
 *  它是爪牙（isMinion）：神官一死战斗就结束，信徒活着也没用。
 */
class KinFollowerRole final : public Enemy {
   public:
    // 额度区间 58-59，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 58;
    static constexpr int MAX_MAX_HEALTH = 59;

    static constexpr int QUICK_SLASH_DAMAGE = 5;    // 快斩
    static constexpr int BOOMERANG_DAMAGE = 2;      // 回旋镖每段
    static constexpr int BOOMERANG_HITS = 2;        // 回旋镖段数（共 4）
    static constexpr int POWER_DANCE_STRENGTH = 2;  // 力量之舞

    // explicit 防止生命值整数被隐式当成一只怪物。直接构造仍可使用工厂掷出的生命值。
    explicit KinFollowerRole(int maxHealth = MIN_MAX_HEALTH);

    // override 检查参数和限定符。即使某招用不到站位，也要保留 int 参数，才能经基类接口调用。
    void rollIntent(BattleField& field, int slot) override;

    /** @brief 爪牙：不构成胜利条件。
     *  只要神官还活着，打死信徒也不结束战斗；神官一死，信徒直接被忽略。
     */
    bool isMinion() const override { return true; }

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_PROMPT_GATEWAY_KIN_FOLLOWER_ROLE_H
