// Classes/core/battle/BattleField.h
// 战场：一次战斗里「场上有什么」。
// 只负责单位的存放、摆位、召唤与查询，不推进回合，也不持有牌堆——
// 那些属于 Battle。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_BATTLE_BATTLE_FIELD_H
#define SLAY_THE_LIMIT_CORE_BATTLE_BATTLE_FIELD_H

#include <cstddef>
#include <functional>
#include <memory>
#include <random>
#include <vector>

#include "core/cards/Card.h"
#include "core/roles/BaseRole.h"

class Enemy;

/**
 * @brief 战场：敌人容器的唯一持有者。
 *
 * @details 改造前敌人被拆成三份数据存在 Battle 里
 *          （enemyStorage 拥有对象、enemies 排好序、enemyPositions 记站位），
 *          再加一份 field.enemies 的拷贝，一共四份，同步全靠纪律。
 *          现在收敛成一份：`byPosition`，下标就是站位号。
 *
 * @note 站位是稠密的：下标 == 站位，不允许空洞。
 *       这条约定让 Intent::execute 里 DEFEND 的 `[slot]` 从「碰巧对」
 *       变成「构造上就对」，也是召唤能直接追加到末尾的前提。
 */
class BattleField {
   public:
    /**
     * @brief 摆一个空战场。
     * @param player      玩家角色，必须比战场活得久。
     * @param random      本场战斗的随机源，造怪掷血量、敌人抽随机数都走它。
     * @param discardPile 玩家的弃牌堆，敌人「洗入状态牌」时用。
     *                    牌堆仍归 Battle 所有，战场只借一个引用。
     */
    BattleField(BasePlayerRole& player, std::mt19937& random,
                std::vector<CardIdEnum>& discardPile);

    BattleField(const BattleField&) = delete;
    BattleField& operator=(const BattleField&) = delete;

    // ---- 摆场 ----

    /** @brief 按怪物编号造一只怪，摆到指定站位。
     *
     *  @param position 必须是当前敌人数量，也就是「紧接在末尾」。
     *                  不满足时抛 std::invalid_argument——稠密站位是靠这条
     *                  校验守住的，宁可启动就报错，也不要留下会指错怪的战场。
     */
    Enemy& addEnemy(MonsterIdEnum monster, int position);

    /** @brief 同上，按角色编号造。给只有 RoleIdEnum 的旧调用方用。 */
    Enemy& addEnemy(RoleIdEnum id, int position);

    /** @brief 召唤：造一只怪追加到末尾，返回新单位。
     *
     *  这是「召唤」唯一的入口。位置由战场自己算，调用方不用关心
     *  现在场上有几个敌人——位置永远是「当前数量」。
     */
    Enemy& summon(MonsterIdEnum monster);

    // ---- 查询 ----

    int getEnemyCount() const {
        return static_cast<int>(byPosition.size());
    }

    Enemy& getEnemyAt(int index);
    const Enemy& getEnemyAt(int index) const;

    const std::vector<Enemy*>& getEnemies() const { return byPosition; }

    BasePlayerRole& getPlayer() { return *player; }
    const BasePlayerRole& getPlayer() const { return *player; }

    const std::vector<BasePlayerRole*>& getPlayers() const { return players; }

    /** @brief 额外加一个玩家。目前只有多玩家测试会用，正式流程是单人。 */
    void addPlayer(BasePlayerRole& extra) { players.push_back(&extra); }

    std::mt19937* getRandomEngine() { return random; }

    std::vector<CardIdEnum>* getDiscardPile() { return discard; }

    // ---- 判定 ----

    /** @brief 敌人是不是已经清场。
     *
     *  爪牙不算数：只要还有非爪牙的敌人活着，战场就没清干净；
     *  反过来非爪牙全灭就算清场，爪牙剩多少血都不管。
     */
    bool isCleared() const;

    // ---- 遍历 ----

    /** @brief 这一刻该行动的敌人数量。
     *
     *  endTurn 在遍历前先取一次，用它当循环上界：
     *  敌人行动时可能召唤新单位，把 byPosition 撑大，
     *  而新单位这一回合不该动（它还没有意图），
     *  直接用 size() 当上界会让新单位被遍历到。
     */
    std::size_t getActingCount() const { return byPosition.size(); }

    /** @brief 遍历全体敌人（含已阵亡的）。 */
    void forEachEnemy(const std::function<void(Enemy&)>& fn);

    /** @brief 遍历全体存活敌人。 */
    void forEachAliveEnemy(const std::function<void(Enemy&)>& fn);

    /** @brief 第几回合，从 1 开始。
     *
     *  公开成员而不是 getter：几乎所有敌人的招式循环都直接读它
     *  （`(field.turn - 1) % 4` 这类写法遍布 24 个 rollIntent），
     *  包一层只会让调用点变长，没有封装收益。
     */
    int turn = 1;

   private:
    // 拥有对象。byPosition 里都是指向这里的裸指针。
    std::vector<std::unique_ptr<BaseRole>> storage;

    // 下标 == 站位号。稠密，不含空洞。
    std::vector<Enemy*> byPosition;

    std::vector<BasePlayerRole*> players;

    BasePlayerRole* player = nullptr;
    std::mt19937* random = nullptr;
    std::vector<CardIdEnum>* discard = nullptr;
};

#endif  // SLAY_THE_LIMIT_CORE_BATTLE_BATTLE_FIELD_H
