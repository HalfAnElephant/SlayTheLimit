// Classes/core/buffs/Buff.h
// 状态效果（buff / debuff）的数据定义。
// 运算层文件：本文件不允许 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_BUFFS_BUFF_H
#define SLAY_THE_LIMIT_CORE_BUFFS_BUFF_H

// 层数上限。防止「力量 +999」这类数值把伤害算成 int 溢出。
constexpr int MAX_BUFF_STACKS = 999;

class BaseRole;

/** @brief buff 的种类。
 *
 *  加一种新 buff 需要动三个地方：
 *    1. 这里加一个枚举值；
 *    2. Buff.cpp 的 BUFF_TABLE 里补一行元数据；
 *    3. 如果它有主动效果，在 Buff::trigger 的 switch 里加一个 case。
 *  查询式的 buff（易伤、力量这种）不需要第 3 步，BaseRole 会直接读层数。
 */
// 状态种类决定具体规则，层数另存于实例。强类型枚举防止误把层数作为状态编号。
enum class BuffTypeEnum {
    VULNERABLE,  // 易伤：受到伤害 +50%，层数只延长持续时间
    WEAK,        // 虚弱：造成伤害 -25%，层数只延长持续时间
    POISON,      // 中毒：回合开始损失等同层数的生命，无视格挡
    STRENGTH,    // 力量：造成的伤害 +N
    DEXTERITY,   // 敏捷：获得的格挡 +N
    THORNS,      // 荆棘：受到攻击时对攻击者造成 N 点伤害
    SHRINK,      // 缩小：造成伤害 -30%，不叠加，施加者死亡后解除
    FRAIL,       // 脆弱：获得的格挡 -25%，层数只延长持续时间
    SLIPPERY,    // 滑溜：接下来 X 次失去生命时只扣 1 点，用一次减一层
    TERRITORIAL, // 领地意识：自己回合结束时获得 N 点力量
    ARTIFACT,    // 人工制品：抵消下一次施加在自己身上的负面状态
    CONSTRICT,   // 紧缠：回合结束时失去等同层数的生命，直到施加者死亡
    ENTANGLE,    // 缠结：攻击牌耗能 +1，持续 X 回合
    SLOW,        // 缓慢：本回合玩家每打出一张牌，受到的攻击伤害 +10%
    CRASH,       // 横冲直撞：额度降到层数以下时被击晕，进入阶段二
    DAZE,        // 昏眩：本回合只能打出 1 张牌
    BUFFER,      // 缓冲：抵消一次额度损失
    COUNT,
};

/** @brief buff 在什么时候起作用。
 *
 *  分成三类，因为这三类需要完全不同的处理方式：
 *    - PASSIVE    没有「触发」这个动作，别人来问我层数时才算数；
 *    - TURN_START 轮到我了要主动做点什么（扣血），必须有人来调它；
 *    - TURN_END   我的回合结束时做点什么（涨力量），同样得有人来调。
 */
// 触发时机与状态种类分开，同一时机可以处理多种状态，无需让回合调度逐个认识它们。
enum class BuffTimingEnum {
    PASSIVE,     // 持续有效，靠查询生效：易伤、虚弱、力量、敏捷、荆棘、缩小
    TURN_START,  // 自己回合开始时主动结算：中毒
    TURN_END,    // 自己回合结束时主动结算：领地意识
};

// 同种状态共用的说明数据独立于每个角色的层数。查表可以复用名称等信息，新增实例无需复制整份说明。
/** @brief 一种 buff 的静态描述，运行时只读。
 *
 *  和 Buff 分开存放的原因：Buff 是「挂在某个角色身上的一份状态」，
 *  每份都有自己的层数；BuffInfo 是「这类 buff 的规则」，全局只有一份。
 *  集中成一张表，加 buff 时只需要在表里补一行，不用到处写 if。
 */
struct BuffInfo {
    BuffTypeEnum type;        // 种类，和表的下标一一对应
    const char* name;         // 显示名，如 "易伤"
    const char* description;  // 一句话说明，给 UI 的 tooltip 用
    BuffTimingEnum timing;    // 什么时候触发
    bool decays;              // 每轮结束是否减一层
    bool debuff;              // 是否负面效果（UI 用红色显示）

    // 是否叠加。缩小的规则是「不叠加」，上几次都只有一份效果。
    // 有默认值，所以表里那些会叠加的 buff 不用显式写。
    bool stacks = true;

    // 是否跟施加者绑定：施加者一死，这条 buff 立刻失效。
    // 缩小、紧缠这类「直到施加者死亡」的状态才需要置 true。
    bool linkedToSource = false;
};

/** @brief 查询某种 buff 的静态描述。
 *  @note 枚举和表必须一一对应，查不到说明代码写错了，直接抛异常。
 */
const BuffInfo& getBuffInfo(BuffTypeEnum type);

/** @brief 这种 buff 是不是负面状态。
 *
 *  人工制品要靠它决定拦不拦，UI 也靠它决定用什么颜色。
 *  实现直接读 BUFF_TABLE 的 debuff 列，不要在别处再维护第二份名单——
 *  两份名单迟早会不同步。
 */
bool isDebuffBuff(BuffTypeEnum type);

// 同一状态在不同角色身上有各自的层数和时机，角色因此持有一组 Buff。按类型选择效果，增加简单状态无需新增派生类。
// source 允许为空，用来追溯施加者。它不拥有角色，使用前要保证来源仍然有效。快照恢复还需重新建立这种关系。
// 把内部状态留在 private，普通调用者按规则触发或调整层数，友元 Battle 可读取恢复所需的细节。
/** @brief 挂在角色身上的一份 buff：种类 + 剩余层数。
 *
 *  层数同时承担两个含义，这是本系统最重要的约定：
 *    - 对「易伤 / 虚弱」：层数 = 还能持续几轮，效果强度恒定；
 *    - 对「中毒 / 力量 / 敏捷 / 荆棘」：层数 = 数值大小。
 */
class Buff {
    friend class Battle;
   public:
    /** @param source 施加者。只有 linkedToSource 的 buff 会用到它，
     *                其余 buff 传 nullptr 即可。
     */
    Buff(BuffTypeEnum type, int stacks, BaseRole* source = nullptr,
         bool fresh = false);

    BuffTypeEnum getType() const { return type; }

    int getStacks() const { return stacks; }

    // 谁上的。linkedToSource 的 buff 靠它判断「施加者还活着吗」。
    BaseRole* getSource() const { return source; }

    // 再次施加时换成新的施加者。两只量化甲虫先后上缩小，来源要跟到后一只。
    void setSource(BaseRole* next) { source = next; }

    // 层数归零就算到期，由 BaseRole::decayBuffs 负责移除。
    bool isExpired() const { return stacks <= 0; }

    // 叠加层数。重复施加同种 buff 时一律走这里累加，超过上限则截断。
    void addStacks(int amount, bool fresh = false);

    // 减一层。只有 BuffInfo::decays 为 true 的 buff 才会被调用。
    void decay() { --stacks; }

    // 轮末只消耗旧层，新层从下一轮开始参与减层。
    void decayAtTurnEnd();

    /** @brief 执行主动效果。
     *
     *  只有 TURN_START 类 buff 需要实现（目前只有中毒）。
     *  PASSIVE 类 buff 是查询式的，它们的逻辑在 BaseRole 的
     *  modifyOutgoingDamage / modifyIncomingDamage / addBlock 里。
     */
    void trigger(BaseRole& owner) const;

   private:
    BuffTypeEnum type;
    int stacks = 0;
    int freshStacks = 0;

    // 施加者。不拥有对方，只是观察者——对方由 Battle 的 unique_ptr 持有，
    // 生命期覆盖整场战斗，所以这里不会悬空。
    BaseRole* source = nullptr;
};

#endif  // SLAY_THE_LIMIT_CORE_BUFFS_BUFF_H
