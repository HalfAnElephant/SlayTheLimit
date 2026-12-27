// Classes/core/route/EncounterDirector.h
// 出怪逻辑：弱怪池 / 强怪池 / 精英 / Boss。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_DIRECTOR_H
#define SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_DIRECTOR_H

#include <cstdint>
#include <random>
#include <span>
#include <vector>

#include "core/route/Encounter.h"

// 把候选池和本轮尚未抽到的编号分开。draw 会消耗剩余项，不能标 const，两个数量查询则不应改变抽签结果。
// 构造参数中的 span 允许读取不同长度的池，随机引擎按可写引用传递，让连续抽签推进同一条随机序列。
/** @brief 抽签袋：不放回地抽，抽空了自动重新装填并洗牌。
 *
 *  这就是「优先出现没见过的，遍历一遍过后重置池子」的实现：
 *  袋子里剩下的都是还没出过的，全出完了才重新装满。
 *
 *  重新装填时会把「和上一只撞车」的那只换到别的位置，
 *  避免池子刚重置就连续两场遇到同一个遭遇。
 */
class EncounterBag {
   public:
    EncounterBag(std::span<const EncounterIdEnum> pool, std::mt19937& random);

    /** @brief 抽一个遭遇。袋子空了会先重新装填。 */
    EncounterIdEnum draw();

    int getRemaining() const { return static_cast<int>(remaining.size()); }
    int getPoolSize() const { return static_cast<int>(pool.size()); }

   private:
    void refill();

    std::span<const EncounterIdEnum> pool;
    std::vector<EncounterIdEnum> remaining;
    std::mt19937* random;
    EncounterIdEnum lastDrawn;
    bool hasDrawn = false;
};

// 在章节和战斗之间协调抽签。组合不同的袋子就能分别管理遭遇池，单个袋子无需了解章节进度。
// 单参数构造标 explicit，防止传入普通整数时隐式创建新的随机流程。复现一局还要保证抽签顺序和次数相同。
/** @brief 一局游戏的出怪调度器。
 *
 *  规则照《杀戮尖塔 2》的 Overgrowth：
 *    - 前 3 场普通战斗从弱怪池抽，不放回；
 *    - 之后的普通战斗从强怪池抽，不放回，抽完重置；
 *    - 精英战斗从精英池抽，同样不放回、抽完重置；
 *    - Boss 在章节开始时就定下来，整章不变。
 *
 *  地图只负责说「这里是普通/精英/Boss 房间」，具体出什么由这里决定，
 *  地图不需要认识任何一只怪物。
 */
class EncounterDirector {
   public:
    /** @brief 用一局的种子初始化。
     *
     *  同一个种子跑出来的遭遇顺序、每场战斗的敌人血量掷点完全一致，
     *  方便复现 bug 和写断言。
     */
    explicit EncounterDirector(std::uint32_t seed);

    // 主线按章独立抽签，续局只需重放本章经过的战斗节点。
    EncounterDirector(std::uint32_t seed, int chapter);

    /** @brief 普通战斗：前 3 场走弱池，之后走强池。 */
    EncounterIdEnum nextCombat();

    /** @brief 进入新的一章。
     *
     *  做两件事：把「前 3 场」的计数清零，并重新抽本章 Boss。
     *
     *  **不重新播种**。整局只有一个随机引擎，种子在对局开始时就固定，
     *  之后所有抽取都从同一条流里来。所以同一局、同一章、同一场，
     *  结果永远一致；换一章只是从流里继续往下取，不是另起一条流。
     */
    void startChapter();

    /** @brief 精英战斗。 */
    EncounterIdEnum nextElite();

    /** @brief 本章 Boss，章节开始时已定好。 */
    EncounterIdEnum getBoss() const { return bossEncounter; }

    /** @brief 给本场战斗一个种子，交给 Battle 用。
     *
     *  从同一个引擎里取，所以「地图种子 → 出怪 → 敌人血量」是一条链，
     *  不会出现两处各掷各的、复现不了的情况。
     */
    std::uint32_t nextBattleSeed() {
        return static_cast<std::uint32_t>(random());
    }

    /** @brief 还剩几场弱池战斗。UI 和调试用。 */
    int getRemainingWeakCombats() const { return weakCombatsLeft; }

   private:
    // 声明顺序即初始化顺序：三个袋子都持有 random 的指针，必须排在它后面。
    std::mt19937 random;
    EncounterBag weakBag;
    EncounterBag strongBag;
    EncounterBag eliteBag;
    EncounterIdEnum bossEncounter = getBossPool().front();
    int weakCombatsLeft = 3;
};

#endif  // SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_DIRECTOR_H
