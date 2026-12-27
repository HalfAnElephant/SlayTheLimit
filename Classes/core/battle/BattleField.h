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

// storage 用 unique_ptr 管理怪物寿命，byPosition 用指针表示站位。重排索引无需复制派生对象，也避免按基类值存储导致的对象切片。
// 玩家、随机引擎和弃牌堆由外部提供，借用期间必须有效。禁止复制避免两套索引混用同一批外部状态。
// getEnemyAt 的两个重载按战场的 const 属性选择返回类型。getEnemies 的 const vector 只保护容器，里面的 Enemy* 仍能修改敌人。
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
    friend class Battle;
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
    int liveAssistants() const;

    /** @brief 结算亡语：阵亡单位退场，召唤物顶替它的站位。
     *
     *  扫一遍全体敌人，取走每具尸体的亡语并就地召唤。
     *  没有亡语的尸体原样留在战场上（视图显示「已倒下」），
     *  因为普通敌人倒下后仍要占着站位给玩家看清战果。
     *
     *  为什么是「顶替」而不是「追加到末尾」：
     *  站位号会被已经掷好的意图引用（DEFEND 的 slot），
     *  顶替不会让任何其他单位的下标变化，那些意图就仍然指向原来那只。
     *
     *  重复调用是安全的：亡语取走即清空，同一具尸体只会召唤一次。
     */
    void resolveDeaths();

    // ---- 查询 ----

    int getEnemyCount() const {
        return static_cast<int>(byPosition.size());
    }

    /** @brief 战场阵容的版本号，每变一次加一。
     *
     *  视图靠它判断要不要重建立绘。光看数量不够：
     *  「尸体被召唤物顶替」时数量不变，但立绘必须换人。
     */
    int getGeneration() const { return generation; }

    Enemy& getEnemyAt(int index);
    const Enemy& getEnemyAt(int index) const;

    // 不能经返回值增删元素，但仍可经元素指针调用非 const 方法。只读单个敌人时优先使用 const 版 getEnemyAt。
    const std::vector<Enemy*>& getEnemies() const { return byPosition; }

    BasePlayerRole& getPlayer() { return *player; }
    const BasePlayerRole& getPlayer() const { return *player; }

    const std::vector<BasePlayerRole*>& getPlayers() const { return players; }

    /** @brief 追加同场玩家，按玩家分别记录出牌次数。 */
    void addPlayer(BasePlayerRole& extra) {
        players.push_back(&extra);
        cardCounts.emplace_back();  // 计数表和 players 一一对应，必须同步长
    }

    // ---- 出牌计数 ----

    /** @brief 记一次出牌。由 Battle::tryPlayCard 在出牌成功后调用。
     *
     *  同时累加「本回合」和「整场」两个计数。
     *  传进来的角色必须在这个战场上，否则抛 std::invalid_argument——
     *  记错人比不记更糟，宁可当场报错。
     */
    void recordCardPlayed(BasePlayerRole& who, CardIdEnum card = CardIdEnum::TOKEN_THROW);

    /** @brief 这名角色本回合打出了几张牌。回合开始时归零。 */
    int getCardsPlayedThisTurn(const BasePlayerRole& who) const;

    /** @brief 这名角色整场战斗打出了几张牌。整场不清零。 */
    int getCardsPlayedTotal(const BasePlayerRole& who) const;

    /** @brief 新回合开始：把所有人的「本回合出牌数」清零。
     *
     *  整场累计不动——那是跨回合的统计，清掉就没意义了。
     */
    void resetTurnCardCounts();

    std::mt19937* getRandomEngine() { return random; }

    std::vector<CardIdEnum>* getDiscardPile() { return discard; }

    void discardStatus(CardIdEnum id, int count);
    void disruptDraw(int operation, int count);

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
    int nextEnergyLoss = 0;
    int sealedUntil = 0;
    CardIdEnum lastCard = CardIdEnum::TOKEN_THROW;
    bool hasLastCard = false;
    std::vector<CardIdEnum>* draw = nullptr;
    std::vector<CardIdEnum>* sealed = nullptr;

   private:
    // 每名玩家的出牌计数，和 players 同下标一一对应。
    //
    // 为什么放在战场而不是 Battle：
    //   「这一回合已经打了几张」是场上事实，敌人的招式要读它
    //   （缓慢按出牌数叠增伤、昏眩限制本回合出牌数），
    //   而 rollIntent / Intent::execute 只拿得到 BattleField。
    // 按玩家分别保存本回合与整场计数。回合切换只清前者，累计触发条件仍能查询后者。
    // 嵌套在 private 区域，外部通过角色查询，无需了解 cardCounts 与 players 的下标对应关系。
    struct PlayerCardCount {
        int thisTurn = 0;  // 本回合已打出的张数，startTurn 时清零
        int total = 0;     // 整场累计，本场战斗内不清零
    };

    std::vector<PlayerCardCount> cardCounts;

    /** @brief 找玩家在 players 里的下标，找不到返回 -1。
     *  玩家数量是个位数，线性查找足够，也不用额外维护哈希表。
     */
    int indexOfPlayer(const BasePlayerRole& who) const;

    // 拥有对象。byPosition 里都是指向这里的裸指针。
    std::vector<std::unique_ptr<BaseRole>> storage;

    // 下标 == 站位号。稠密，不含空洞。
    std::vector<Enemy*> byPosition;

    std::vector<BasePlayerRole*> players;
    BattleField* partnerPiles = nullptr;

    // 阵容版本号，见 getGeneration()。只在「场上有哪些单位」变化时自增。
    int generation = 0;

    BasePlayerRole* player = nullptr;
    std::mt19937* random = nullptr;
    std::vector<CardIdEnum>* discard = nullptr;
};

#endif  // SLAY_THE_LIMIT_CORE_BATTLE_BATTLE_FIELD_H
