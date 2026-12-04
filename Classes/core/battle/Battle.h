#pragma once

#include "core/battle/BattleField.h"
#include "core/roles/enemies/Enemy.h"
#include "core/cards/Card.h"
#include "core/route/Encounter.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

/**
 * @brief 卡牌可以被放进的区域。
 * @details 只描述「这场战斗里的哪个牌堆」，和全局卡组无关：
 *          Battle 的四个容器都是构造函数里从传入的牌组拷贝出来的副本，
 *          战斗结束随 Battle 一起析构，改不到外面的任何东西。
 * @note 故意没有「消耗堆」。消耗堆只接收玩家原本就有的牌（打出的消耗牌、
 *       回合末的虚无牌），属于「移动」而不是「生成」，塞进 addCard 会模糊语义。
 */
enum class CardZoneEnum {
    DRAW_PILE_TOP,  // 抽牌堆顶：下一张就抽到它
    HAND,           // 手牌：满了会溢出到弃牌堆
    DISCARD_PILE,   // 弃牌堆
};

/**
 * @brief Battle 类表示一场战斗的状态和逻辑。
 * @details Battle
 类管理玩家角色和敌人的状态，包括血量、能量、手牌、弃牌堆等。它提供了尝试出牌和结束回合的功能，并在战斗结束时判断胜负。
 * @note Battle 类不处理图形界面和用户输入，这些由 BattleView 类负责。Battle
 类只关注战斗的核心逻辑和状态管理。
 */
class Battle {
   public:
    static constexpr int CARDS_PER_TURN = 5;   // 每回合初获得的卡牌数
    static constexpr int MAX_HAND_SIZE = 10;   // 手牌上限

    // 默认遭遇是 1111 比特啃咬虫；等路线系统接进来后由地图决定具体遭遇。
    explicit Battle(RoleIdEnum enemyId = RoleIdEnum::BIT_NIBBLER);
    Battle(RoleIdEnum enemyId, const std::vector<CardIdEnum>& deck,
           int startingHealth, std::uint32_t seed = makeRandomSeed());

    /** @brief 按遭遇摆场。
     *
     *  编队由地图层决定：地图从 EncounterDirector 拿到遭遇编号，
     *  连同本场战斗的种子一起传进来。Battle 不认识「这一章该出什么怪」，
     *  只负责把遭遇表里的编队摆上场。
     *
     *  @param encounter     要打的遭遇，编队和站位都写在遭遇表里。
     *  @param deck          本场战斗的牌组副本。
     *  @param startingHealth 玩家进场时的额度。
     *  @param seed          本场战斗的随机种子，由地图统一分配。
     */
    Battle(EncounterIdEnum encounter, const std::vector<CardIdEnum>& deck,
           int startingHealth, std::uint32_t seed);

    Battle(Battle&&) = delete;  // field 指向本对象的弃牌堆和随机源。
    static std::vector<CardIdEnum> createStarterDeck();

    /** @brief 造一个随机种子，给不关心复现的调用方用。 */
    static std::uint32_t makeRandomSeed();

    /** @brief 玩家角色的可变引用。
     *
     *  只给「战前布置」和测试用，比如手工挂一层昏眩来验证出牌上限。
     *  正常战斗流程里玩家状态都该由 Battle 自己改，
     *  别拿它当后门直接调血量。
     */
    BasePlayerRole& getPlayer() { return playerRole; }
    const BasePlayerRole& getPlayer() const { return playerRole; }

    /** @brief 玩家本回合打出了几张牌。新回合开始时归零。 */
    int getCardsPlayedThisTurn() const {
        return field.getCardsPlayedThisTurn(playerRole);
    }

    /** @brief 玩家整场战斗打出了几张牌。本场战斗内不清零。 */
    int getCardsPlayedTotal() const {
        return field.getCardsPlayedTotal(playerRole);
    }

    // 主位敌人。单怪战斗就是它；多怪战斗请改用 getEnemies()。
    const BaseRole& getEnemy() const { return field.getEnemyAt(0); }
    const Intent& getEnemyIntent() const {
        return field.getEnemyAt(0).getCurrentIntent();
    }

    const std::vector<Enemy*>& getEnemies() const { return field.getEnemies(); }
    int getEnemyCount() const { return field.getEnemyCount(); }

    /** @brief 战场阵容的版本号，每变一次加一。
     *
     *  视图用它判断要不要重建立绘：光比数量发现不了
     *  「尸体被召唤物顶替」——那种情况数量是不变的。
     */
    int getEnemyGeneration() const { return field.getGeneration(); }

    Enemy& getEnemyAt(int index) { return field.getEnemyAt(index); }
    const Enemy& getEnemyAt(int index) const { return field.getEnemyAt(index); }

    // 这个敌人在遭遇表里登记的站位号（0 是主位）。
    // 战场是稠密的：下标就是站位，所以直接返回下标。
    int getEnemyPosition(int index) const { return index; }
    const std::vector<CardIdEnum>& getHand() const { return hand; }

    // 消耗堆：本场战斗中已被消耗的牌，不参与任何洗牌。
    const std::vector<CardIdEnum>& getExhaustPile() const { return exhaustPile; }

    // 消耗堆张数。「陈年旧案」「契约终章」这类牌要靠它算数值，
    // 所以单独开一个只读数字接口，调用方不用去碰容器。
    int getExhaustCount() const { return static_cast<int>(exhaustPile.size()); }

    // 抽牌堆 / 弃牌堆张数。HUD 要显示「还剩几张」，测试也靠它们断言。
    int getDrawPileCount() const { return static_cast<int>(drawPile.size()); }
    int getDiscardPileCount() const {
        return static_cast<int>(discardPile.size());
    }
    bool isOver() const {
        if (!getPlayer().isAlive()) {
            return true;  // 玩家倒下，战斗立刻结束
        }
        // 胜负判定交给战场：爪牙不构成胜利条件，
        // 同源集群里打死两只信徒不算赢，只要神官还站着战斗就得继续。
        return field.isCleared();
    }

    /** @brief 昏眩生效时，一回合最多能打出几张牌。 */
    static constexpr int DAZE_CARD_LIMIT = 1;

    /** @brief 本回合还能不能再打一张牌。
     *
     *  昏眩生效时上限降到 DAZE_CARD_LIMIT，其余情况不限。
     *  tryPlayCard 和手牌变灰都读它，保证「亮着就能打、灰着就打不出去」。
     *
     *  判据是「本回合已经打出的张数」而不是剩余算力：
     *  昏眩限制的是出牌次数，0 费的牌也照样打不出去。
     */
    bool canPlayMoreCards() const;

    /** @brief 打出一张手牌。
     *
     *  @param handIndex 手牌下标。
     *  @param target    目标敌人的下标，默认 0 号位（主位）。
     *                   目前界面还不支持选目标，所以总是打主位；
     *                   接口先留出来，等选目标做进界面就不用再改签名。
     */
    bool tryPlayCard(std::size_t handIndex, int target = 0);
    void endTurn();

    /** @brief 往指定区域加牌，只影响本场战斗。
     *
     *  手牌区域是逐张判断的：每放一张都重新看手牌满没满。
     *  所以「手牌 8/10 时加 5 张」的结果是 2 张进手牌、3 张进弃牌堆，
     *  而不是先判断一次「放得下 5 张吗」然后整体放弃。
     *
     *  @param card  要加的牌。
     *  @param zone  加到哪个区域。
     *  @param count 加几张，默认 1。
     */
    void addCard(CardIdEnum card, CardZoneEnum zone, int count = 1);

    /** @brief 抽牌：从抽牌堆进手牌，一张一张抽。
     *
     *  手牌满了 → 这张牌照样被抽出来，但放不进手牌，直接进弃牌堆。
     *  抽牌效果是「抽 N 张」，手牌满了只是留不住，抽牌这个动作本身已经发生。
     *
     *  和 addCard 的区别：
     *    抽牌是「移动」已有的牌，手牌满了就流进弃牌堆；
     *    加牌是「生成」一张牌，手牌满了同样进弃牌堆，
     *    但它是凭空多出来的，不能留在抽牌堆里等下次抽。
     *
     *  @param count 想抽几张。抽牌堆空时自动把弃牌堆洗回来。
     */
    void drawCards(int count);

    /** @brief 这张牌当前的实际费用。
     *
     *  和 getCard(id).cost 的区别只有缠结：玩家身上有缠结时，攻击牌 +1 费。
     *  出牌判定（tryPlayCard）和手牌 UI（BattleHand 的 canAfford）必须都走
     *  这个函数，否则会出现「卡片亮着能点、点了却没反应」——
     *  UI 按 1 费判断够用，逻辑却要 2 费。
     */
    int getCardCost(std::size_t handIndex) const;

   private:
    void startTurn();

    /** @brief 结算一条卡牌效果。
     *
     *  从 tryPlayCard 里抽出来，让「一张牌有多个效果」变成一次简单的遍历：
     *  遍历本身在 tryPlayCard 里，这里只负责「一条效果怎么落地」。
     *  加新的 CardEffectEnum 时只需要在这里加一个 case。
     *
     *  @param effect  要结算的效果。
     *  @param primary 这张牌打出去时选中的敌人。作为
     *                 CardTargetEnum::ENEMY 的解析依据。
     */
    void resolveEffect(const CardEffect& effect, Enemy& primary);

    /** @brief 把一个目标标记解析成实际要作用的角色列表。
     *  @details 多段伤害每段都会重新调一次，所以：
     *           - 随机目标每段单独重摇，可能打到不同的敌人；
     *           - 上一段打死的敌人在下一段自动被跳过。
     *  @return 存活的目标列表。全死光时返回空列表。
     */
    std::vector<BaseRole*> resolveTargets(CardTargetEnum target, Enemy& primary);

    /** @brief 两个构造函数共用的收尾：校验、扣初始额度、洗牌、开首回合。 */
    void finishSetup(int startingHealth);

    // 玩家角色目前固定为 Claude。
    // 等角色选择接进来后，改成由构造函数传入 RoleIdEnum。
    std::unique_ptr<BaseRole> player = createRole(RoleIdEnum::CLAUDE);
    BasePlayerRole& playerRole = *player->asPlayer();

    std::mt19937 randomEngine;
    std::vector<CardIdEnum> drawPile;
    std::vector<CardIdEnum> hand;
    std::vector<CardIdEnum> discardPile;

    // 消耗堆。单独放一个容器，而不是和弃牌堆混在一起：
    // 「抽牌堆空了把弃牌堆洗回来」那句只 swap drawPile 和 discardPile，
    // 消耗堆天然被排除在外，不需要额外写判断。
    std::vector<CardIdEnum> exhaustPile;

    // 战场：敌人容器、站位、召唤都归它管。
    // 声明必须排在 randomEngine / discardPile 之后——它要拿这两者的引用。
    // 牌堆本身仍然归 Battle 所有，战场只借引用，不拥有。
    BattleField field{playerRole, randomEngine, discardPile};
};
