// Classes/core/roles/enemies/Enemy.h
// 敌方单位：在 BaseRole 之上增加意图和每回合行动。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ENEMY_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ENEMY_H

#include <optional>
#include <random>
#include <string>
#include <vector>

#include "core/battle/BattleField.h"
#include "core/cards/Card.h"
#include "core/roles/BaseRole.h"

// 战场本身已经独立成类，见 core/battle/BattleField.h。
// 这里只保留「敌人视角」需要的东西：意图和每回合行动。

/** @brief 从战场的随机源取一个 [0, bound) 的整数。
 *  没有随机源（或 bound <= 1）时返回 0，保证行为可预测。
 */
int nextRandom(BattleField& field, int bound);

// 把出招和执行分开。预告时保存攻击数值、段数和目标等信息，执行时再拿到真实战场。重复查看 describe 不需要重新抽招。
// attackMulti 等静态工厂能在没有现成对象时创建意图。带参数的构造器放在 private，减少调用者把段数填到站位等错误。
// execute 末尾的 const 约束意图自身。参数 Enemy& 和 BattleField& 仍可修改，因此执行攻击可以扣血，const 并不保证函数没有副作用。
/** @brief 敌人这一回合要做的事。所有意图都收在这一个类里。 */
class Intent {
    friend class Battle;
   public:
    /** @brief 意图种类。加新意图时在这里加一项。 */
    // 意图种类决定其余参数如何解释。读取数值前先看种类，避免把防御量当作伤害。
    enum class IntentTypeEnum {
        NONE,                // 还没决定
        ATTACK,              // 攻击：对全体玩家，不选目标
        DEFEND,              // 格挡：给指定站位的敌人
        BUFF,                // 上状态：给自己，或给全体玩家
        ADD_CARD,            // 往玩家的弃牌堆洗入状态牌，例如「黏液」
        ATTACK_AND_DEBUFF,   // 打一下顺便给玩家上状态，例如「脆弱孢子」
        ATTACK_AND_BUFF,     // 打一下顺便给自己上状态，例如「能量球」
        ATTACK_AND_ADD_CARD,  // 打一下顺便往弃牌堆洗入状态牌，例如「肢解」
        ADD_CARD_AND_BUFF,    // 洗牌顺便给自己上状态，例如「扭动」
        SUMMON,               // 召唤：按怪物编号造一只新单位，例如「虚幻孢子」
        STUN,                 // 眩晕：这一回合不行动，例如蠕虫进程出场
        PRESSURE,             // 牌堆、算力与终止等特殊规则
    };

    Intent() = default;  // 默认 NONE，表示“还没决定”

    // ---- 造意图：敌人按需调用 ----
    static Intent attack(int damage);  // 攻击全体玩家

    /** @brief 多段攻击：打 hits 下，每下 damage 点。
     *
     *  旋风、狂乱撕扯这类招式是「2×3」而不是「一次 6 点」——
     *  区别在于每一段都会单独结算格挡和易伤，拆成多段后
     *  格挡薄的单位会多掉血，这是原版的结算方式。
     */
    static Intent attackMulti(int damage, int hits);

    /** @brief 攻击全体玩家，同时给全体玩家上 buff。
     *
     *  缺陷孢子的「脆弱孢子」是 8 点伤害 + 2 层脆弱，两件事在同一个意图里。
     */
    static Intent attackAndDebuff(int damage, BuffTypeEnum type, int stacks);

    /** @brief 攻击全体玩家，同时给自己上状态。
     *
     *  「打一下 + 自己涨力量」这类招式，例如算力果实的「能量球」：
     *  3 点伤害 + 2 点力量。拆成两个意图会让意图栏显示成两件事。
     *
     *  执行顺序是先打后上，所以这一下不会吃到本次才涨的力量，
     *  和 attackAndDebuff「先打后上状态」保持一致。
     */
    static Intent attackAndBuff(int damage, BuffTypeEnum type, int stacks);

    /** @brief 攻击全体玩家，同时给自己加格挡。
     *
     *  有些招式是「打一下顺便架住」，比如比特啃咬虫的「犹豫斩击」：
     *  6 点伤害 + 5 点格挡。拆成两个意图会让意图栏显示成两件事，
     *  所以合成一个意图、多带一个格挡值。
     */
    static Intent attackAndBlock(int damage, int selfBlock);


    static Intent defend(int block, int slot);  // 给 slot 号位的敌人加格挡

    /** @brief 攻击全体玩家，同时往玩家的弃牌堆洗入状态牌。
     *
     *  墨影幻灵的「肢解」是 26 点伤害 + 3 张伤口，两件事在同一个意图里。
     *  和 ADD_CARD 的区别是它同时造成伤害；和 ATTACK_AND_DEBUFF 的区别
     *  是它塞进牌堆的是牌，而不是挂在人身上的状态。
     *
     *  执行顺序同样是「先打后塞」：这一下不会吃到本次才洗进来的伤口
     *  （伤口本来也没有即时效果，但保持和另外两个复合意图一致的语义）。
     */
    static Intent attackAndAddCard(int damage, CardIdEnum card, int count);

    // 给自己上状态，例如「力量 +3」。
    static Intent buffSelf(BuffTypeEnum type, int stacks);

    // 给全体存活玩家上状态，例如「易伤 2 层」。和攻击一样不区分站位。
    static Intent debuffPlayers(BuffTypeEnum type, int stacks);

    /** @brief 往玩家的弃牌堆洗入 N 张状态牌。
     *
     *  黏体类怪物靠这招污染牌库：洗进去的「黏液」会占手牌、吃能量。
     *  实际往哪个堆里塞由 BattleField::discardPile 决定，意图本身不持有牌库。
     */
    static Intent addCards(CardIdEnum card, int count);

    /** @brief 往玩家的弃牌堆洗入状态牌，同时给自己上状态。
     *
     *  蠕虫进程的「扭动」是「洗入 1 张感染 + 2 点力量」：
     *  它不造成伤害，所以不能复用 ATTACK_AND_ADD_CARD。
     *
     *  张数存在 value 里（和 ADD_CARD 一致），层数存在 statusStacks 里。
     */
    static Intent addCardsAndBuff(CardIdEnum card, int count, BuffTypeEnum type,
                                  int stacks);

    /** @brief 召唤一只新单位，追加到战场末尾。
     *
     *  @param monster 召唤谁。幻觉菌主的「虚幻孢子」召唤幻觉之眼。
     *
     *  站位不用传：战场永远是稠密的，召唤一律接在末尾，
     *  所以这里只需要知道「召唤谁」。
     */
    static Intent summon(MonsterIdEnum monster);

    /** @brief 眩晕：这一回合什么都不做。
     *
     *  和「晕眩」牌（CardIdEnum::DIZZY）是两回事：那张牌是塞进玩家手牌的垃圾，
     *  这个意图是敌人自己的行动——被击晕的单位这一回合跳过。
     *
     *  用法是在构造函数里 setIntent(Intent::stun())，
     *  这样「出场即眩晕」就变成怪物自己的属性，召唤方不用额外做什么。
     */
    static Intent stun();
    static Intent pressure(int operation, int amount);

    /** @brief 沉睡：这一回合什么都不做，只是文案叫「沉睡」。
     *
     *  和眩晕是同一个种类（都走 STUN 的执行分支），区别只在意图栏显示的字。
     *  遗留巨像第 1 回合用它跳过开场。
     */
    static Intent sleep();

    /** @brief 不行动，意图栏显示 label。
     *
     *  眩晕、沉睡都是它的特例；暂时没实现的招式也用它占位，
     *  这样玩家至少能看到「它这一回合叫什么、但不做事」，
     *  而不是意图栏一片空白。
     */
    static Intent skipTurn(const char* label);

    // ---- 查询 ----
    IntentTypeEnum getKind() const { return kind; }
    bool isNone() const { return kind == IntentTypeEnum::NONE; }
    int getValue() const { return value; }  // 伤害值 / 格挡值 / buff 层数
    int getSlot() const { return slot; }    // 格挡目标站位：只有 DEFEND 用

    // ATTACK 附带给自己加的格挡，没有附带时为 0。
    int getBlock() const { return block; }

    // ATTACK 的段数，普通单段攻击为 1。
    int getHits() const { return hits; }

    // ATTACK_AND_DEBUFF / ATTACK_AND_BUFF 附带的状态层数，其余意图为 0。
    int getStatusStacks() const { return statusStacks; }

    // 上的哪种 buff，只有 BUFF 意图有意义。
    BuffTypeEnum getBuffType() const { return buffType; }

    // BUFF 意图的作用对象：true 是自己，false 是全体玩家。
    bool isSelfTarget() const { return selfTarget; }

    // ADD_CARD 专用：洗入哪张牌。
    CardIdEnum getCardId() const { return card; }

    // ATTACK_AND_ADD_CARD 专用：洗入几张。
    // ADD_CARD 的张数存在 value 里，但复合意图的 value 已经被伤害占用了，
    // 所以单独开一个字段，避免两件事挤在同一个数字上。
    int getCardCount() const { return cardCount; }

    // SUMMON 专用：召唤哪只怪。
    MonsterIdEnum getMonsterId() const { return monster; }

    std::string describe() const;  // 日志用，如“攻击 5 点”

    // ---- 执行：只负责“做”，不负责“记账” ----
    void execute(Enemy& self, BattleField& field) const;

   private:
    Intent(IntentTypeEnum kind, int value, int slot = 0,
           BuffTypeEnum buffType = BuffTypeEnum::VULNERABLE,
           bool selfTarget = false, int block = 0);

    IntentTypeEnum kind = IntentTypeEnum::NONE;  // 意图种类：默认还没决定
    int value = 0;                               // 数值：伤害、格挡或 buff 层数
    int slot = 0;                                // 格挡目标站位：只有 DEFEND 用
    // 上的哪种 buff。只有 BUFF 意图读它，其余意图的取值没有意义。
    BuffTypeEnum buffType = BuffTypeEnum::VULNERABLE;
    bool selfTarget = false;  // BUFF 专用：给自己还是给全体玩家
    int block = 0;            // ATTACK 专用：打完顺手给自己加的格挡
    int hits = 1;             // ATTACK 专用：打几段，普通攻击为 1
    int statusStacks = 0;     // ATTACK_AND_DEBUFF / ATTACK_AND_BUFF 共用：附带几层状态
    CardIdEnum card = CardIdEnum::SLIME;  // ADD_CARD 专用：洗入哪张牌
    int cardCount = 0;  // ATTACK_AND_ADD_CARD 专用：洗入几张
    MonsterIdEnum monster = MonsterIdEnum::BIT_NIBBLER;  // SUMMON 专用：召唤谁

    // STUN 专用：意图栏显示的字。nullptr 表示用默认的「眩晕」。
    // 加这个字段是因为「沉睡」和「眩晕」执行完全相同，
    // 只有玩家看到的文案不一样，没必要为此拆成两种意图种类。
    const char* label = nullptr;
};

// 敌人可以作为 BaseRole 被攻击，又必须公布下一步行动。公有继承让战场能统一持有角色，按 Enemy 接口调度不同怪物。
// rollIntent 是纯虚函数，具体怪物必须决定出招。takeTurn 已有通用执行方式，只有需要额外结算时才重写。
// getCurrentIntent 返回 const 引用，界面能读取预告但不能改招。它引用同一个成员，若要比较换招前后就要先复制一份。
// Battle 和 BattleField 分别负责战斗恢复和战场管理。友元只授权指定类型，普通界面仍受访问控制约束。
/** @brief 敌方单位：在 BaseRole 之上增加“意图”和每回合的行动。
 *
 *  站位不在对象里存，统一由 BattleField 的下标表达，避免两份真相。
 */
class Enemy : public BaseRole {
    friend class Battle;
    friend class BattleField;
   public:
    // 所有敌人都是敌人，派生类不用再各自重写一遍。
    bool isEnemy() const override { return true; }

    // 让基类指针能认出“我是敌人”，对应 BasePlayerRole 的 asPlayer()。
    Enemy* asEnemy() override { return this; }

    /** @brief 是不是「爪牙」。
     *
     *  爪牙不构成胜利条件：只要场上还有非爪牙的敌人活着，战斗就不结束；
     *  反过来，非爪牙全死了就算赢，爪牙还剩多少血都不管。
     *
     *  默认 false。同族信徒、幻觉之眼这类跟着别人出场的怪才重写成 true。
     */
    virtual bool isMinion() const { return false; }
    virtual std::string describeMechanic() const { return ""; }

    /** @brief 阵亡后会不会复活。
     *
     *  默认 false。幻觉之眼常驻「幻象」：它被打死后不算真死，
     *  下一个回合开始时满血站起来，所以战斗流程要在回合开始处问一句。
     *
     *  复活不改变站位——站位是战场给的，对象本身不存站位。
     */
    virtual bool revivesOnDeath() const { return false; }

    /** @brief 满血复活，并把意图清空。
     *
     *  由战斗流程在回合开始处调用，调用前会先问过 revivesOnDeath()。
     *
     *  语义是「重新构造一只同样的怪」：额度回满、格挡清零、意图清空、
     *  身上的状态全部清掉，派生类自己的计数器也会归零（见 onRevive）。
     *
     *  为什么状态必须清掉：Battle::endTurn 的三段循环都是
     *  if (!foe.isAlive()) continue，尸体在死亡期间既不 tickBuffs 也不
     *  decayBuffs。不清的话，易伤/虚弱会原样冻到复活那一刻——
     *  那不是复活，是带着死前的伤接着打。
     */
    void revive();

    /** @brief 复活时重置派生类自己的状态。默认什么都不做。
     *
     *  「复活 = 重新构造」这条语义要覆盖到派生类的计数器：
     *  连击次数、某个招式是否已经用过，都得跟着归零，
     *  否则「重新构造」只做到血量这一层。
     */
    virtual void onRevive() {}

    /** @brief 玩家打出了一张牌。默认什么都不做。
     *
     *  给「缓慢」这类要看本回合出牌数的特性用。
     *  由 BattleField::recordCardPlayed 统一广播，怪物不用自己找战场，
     *  也不用在构造时拿一个 BattleField 引用（那会带来生命周期问题）。
     *
     *  只广播给存活单位：尸体不再吃任何状态。
     */
    virtual void onCardPlayed() {}
    virtual void onCardPlayed(CardIdEnum, BasePlayerRole&) { onCardPlayed(); }
    virtual void onDeath(BattleField&) {}

    virtual std::vector<int> getAIState() const { return {}; }
    virtual bool restoreAIState(const std::vector<int>& state) { return state.empty(); }

    /** @brief 取走亡语：阵亡时该召唤谁。没有亡语返回 std::nullopt。
     *
     *  「取走」而不是「查询」：取过就清空，所以同一只怪只会召唤一次。
     *  BattleField::resolveDeaths 每回合都会扫一遍尸体，
     *  如果是纯查询，尸体每回合都会再召唤一只。
     *
     *  用 optional 而不是给 MonsterIdEnum 加一个 NONE：
     *  那个枚举是按号段分档的（1xxx Boss、12xx 小怪），
     *  塞一个 0 进去会破坏「编号即档次」这条约定。
     */
    std::optional<MonsterIdEnum> takeDeathSummon();

    // 本回合意图，永远是有效对象；isNone() 表示还没决定。
    const Intent& getCurrentIntent() const { return intent; }

    /** @brief 回合开始时由战斗流程调用，决定本回合出什么意图。
     *
     *  @param field 当前战场，可以读到回合数、场上还有几个敌人。
     *  @param slot  自己的站位号（0 表示最左）。站位是稠密的，
     *               所以它同时也是自己在战场里的下标。
     *
     *  为什么要把 slot 传进来：有些怪物的起手招式取决于站位，
     *  比如比特啃咬虫两只同时出场时，1 号位从「犹豫斩击」起手、
     *  2 号位从「哈气」起手。站位本身不存进对象，仍然只有 BattleField 一份真相。
     *
     *  field 不是 const：黏体这类怪要抽随机数决定出招，随机源挂在 BattleField 上。
     */
    virtual void rollIntent(BattleField& field, int slot) = 0;

    // 执行当前意图。
    virtual void takeTurn(BattleField& field);

   protected:
    // protected 让具体怪物构造自己的基类部分，并经 setIntent 公布下一招。若接口公开，界面也能任意换招。
    // intent 本身为 private，派生类通过统一入口写入。访问控制限制调用范围，具体参数仍需由选招逻辑保证正确。
    Enemy(RoleIdEnum id, std::string name, int maxHealth);

    // 派生类在 rollIntent() 里用它公布意图。
    void setIntent(Intent next) { intent = next; }

    /** @brief 声明亡语：阵亡时召唤谁。在构造函数里调一次。
     *
     *  只声明不执行——真正的召唤由战场在安全的时机统一结算，
     *  因为召唤会让 byPosition 变长，而声明点往往在掉血的最内层。
     */
    void setDeathSummon(MonsterIdEnum monster) { deathSummon = monster; }

   private:
    Intent intent;  // 本回合意图：默认 NONE

    // 亡语：阵亡时要召唤的怪物。取走即清空。
    std::optional<MonsterIdEnum> deathSummon;
    bool deathResolved = false;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_ENEMY_H
