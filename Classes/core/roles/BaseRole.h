// Classes/core/roles/BaseRole.h
// 运算层的角色基类。本文件不允许 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_BASE_ROLE_H
#define SLAY_THE_LIMIT_CORE_BASE_ROLE_H

#include <memory>
#include <random>
#include <string>
#include <vector>

#include "core/buffs/Buff.h"
#include "core/roles/enemies/MonsterId.h"

// 玩家角色 0~99，敌人用四位编号（1001 起），和 MonsterIdEnum 对齐。
// 统一标识玩家和敌人种类。枚举适合工厂创建时选择类型，创建后的行为差异可交给虚函数。
enum class RoleIdEnum {
    DEEP_SEEK = 0,  // DeepSeek 娘（玩家）
    GPT = 1,        // ChatGPT 娘（玩家）
    CLAUDE = 2,     // Claude 娘（玩家）

    // 敌人占位。给暂时还没有专属枚举值的怪物用。
    ENEMY = 100,

    // ---- 第一章：请求入口 · 小怪 ----
    // 数值直接等于 MonsterIdEnum 里对应的四位编号，方便对照。
    BIT_NIBBLER = 1111,    // 比特啃咬虫
    CACHE_SLIME_S = 1121,  // 缓存黏体·小
    CACHE_SLIME_M = 1122,  // 缓存黏体·中
    LOG_SLIME_S = 1123,  // 日志黏体·小
    LOG_SLIME_M = 1124,  // 日志黏体·中
    QUANTIZATION_BEETLE = 1131,  // 量化甲虫
    CONTEXT_CRAWLER = 1141,      // 上下文蠕虫
    REQUEST_NOISE_SWARM = 1151,  // 请求噪声团（遭遇时 ×3）
    BUG_SPORE = 1161,            // 缺陷孢子
    HALLUCINATION_FOGCAP = 1171,  // 幻觉菌主（召唤幻觉之眼）
    HALLUCINATION_EYE = 1172,     // 幻觉之眼（爪牙，死亡后复活）
    FERAL_PARSER = 1181,         // 原始解析兽
    COMPUTE_JAXFRUIT = 1191,     // 算力果实
    TOKEN_LEECH = 1201,          // Token 吸血虫
    THROTTLE_VINE = 1211,        // 限流藤蔓
    COMPUTE_CONSTRUCT = 1221,    // 算力构装体
    SCRAPER_AXE = 1231,          // 抓取斧手
    SCRAPER_ASSASSIN = 1232,     // 抓取刺客
    SCRAPER_BRUTE = 1233,        // 抓取暴徒
    SCRAPER_CROSSBOW = 1234,     // 抓取弩手
    SCRAPER_TRACKER = 1235,      // 抓取追踪手
    WRIGGLER_PROCESS = 1241,     // 蠕虫进程
    KIN_FOLLOWER = 1251,         // 同族信徒（爪牙）
    THROTTLE_ENFORCER = 1261,  // 限流执行器
    MINI_AGENT = 1271,  // 小型代理（代理叛乱者召唤的爪牙）

    // ---- 第一章：请求入口 · 精英 ----
    ROGUE_AGENT = 1014,  // 代理叛乱者
    LEGACY_COLOSSUS = 1011,  // 遗留巨像
    PATROL_RAPTOR = 1012,    // 巡检猛禽
    PARASITE_PROCESS = 1013,  // 寄生进程

    // ---- 第一章：请求入口 · Boss ----
    // 编号比精英小，但这里按「小怪 / 精英 / Boss」分段，方便对照遭遇表。
    PROTOCOL_BEAST = 1001,  // 协议巨兽
    KIN_PRIEST = 1002,   // 同族神官（「同源集群」遭遇的主位）
    INK_PHANTOM = 1003,  // 墨影幻灵
    GATEKEEPER = 1004,  // 入口守门员

    // ---- 第二章：上下文档案库 ----
    CURATOR = 2001,  // 档案馆主
    MEMORY_JUDGE = 2011,  // 记忆审判官
    CONTEXT_DEVOURER = 2111,  // 上下文吞噬者
    HALLUCINATION_ECHO = 2121,  // 幻觉回声
    SAFETY_REVIEWER = 2131,  // 安全审查员

    // ---- 第三章：算力熔炉 ----
    QUOTA_AUDITOR = 3001,  // 配额审计官
    COMPUTE_PLUNDERER = 3011,  // 算力掠夺者
    ISOLATED_AGENT = 3111,  // 孤立代理
    CONCURRENT_SCHEDULER = 3121,  // 并发调度器
    OVERLOAD_CORE = 3131,  // 过载核心

    // ---- 终章：根内核 ----
    THE_LIMIT = 4001,  // 限界塔
};

/** @brief 把怪物编号翻译成角色编号。
 *
 *  两套枚举的数值是一一对应的——都直接用四位编号，这是它们之间唯一的约定。
 *  加怪物时 MonsterIdEnum 和 RoleIdEnum 必须同时加，否则这里会翻出一个
 *  没有工厂分支的值，createRole 抛异常。
 *
 *  之所以不合并成一个枚举：MonsterIdEnum 是「图鉴/遭遇表」用的静态资料，
 *  RoleIdEnum 是「造对象」用的工厂键，两者将来可能分家
 *  （比如同一只怪有两种形态，图鉴算一种、工厂要两个键）。
 */
RoleIdEnum toRoleId(MonsterIdEnum monsterId);

// 动作名称与具体资源路径分离，同一受击动作能按角色选择不同帧。
enum class AnimationTypeEnum { IDLE, ATTACK, SKILL, HURT, DIE };

// 玩家和敌方角色的基类。
class BasePlayerRole;
class Enemy;

// 玩家和敌人都能成为伤害、治疗和状态的目标。dealDamage 接收 BaseRole&，保留真实对象的动态类型，也允许改变目标生命。
// 工厂返回 unique_ptr<BaseRole>，通过基类指针销毁时需要虚析构，才能先析构具体角色，再释放公共成员。
// getSpritePath 是纯虚函数，迫使具体角色给出资源策略。getAnimationFile 有空串默认值，允许只提供静态图。
// Battle 是友元，能还原快照中的内部值。友元权限不会传给 Battle 的调用者，也不会自动扩展到派生类的私有成员。
/** @brief 战斗单位（玩家角色与敌人）的抽象基类。 */
class BaseRole {
    friend class Battle;
   public:
    virtual ~BaseRole() = default;

    RoleIdEnum getId() const { return id; }
    // 左侧 const 保护返回的字符串，右侧 const 保护本次调用中的角色。引用依赖原角色寿命，销毁角色前要复制需长期保存的名称。
    const std::string& getName() const { return name; }

    // 上限是模板数据，getHealth 是这一局的状态。
    int getMaxHealth() const { return maxHealth; }
    int getHealth() const { return health; }
    bool isAlive() const { return health > 0; }

    // 这两个会修改 health，所以不能加 const。
    void takeDamage(int amount);

    /** @brief 固定伤害：数值写死，不经过任何伤害修正。
     *
     *  和 takeDamage 的区别只有一条：不查易伤。
     *  格挡照样吸收、滑溜照样削成 1 点——这两条约束的是「掉血」这个结果，
     *  和伤害从哪来无关。
     *
     *  适用场景：荆棘反伤、手牌里的「感染」这类「就是掉 N 点」的效果。
     *  它们不该因为被打的人身上有易伤就变成 1.5N。
     */
    void takeFixedDamage(int amount);

    void heal(int amount);

    /** @brief 对目标造成一次「普通伤害」。
     *
     *  这是攻击方发起伤害的唯一入口。和直接调 takeDamage 的区别是：
     *  它会先应用攻击方自己的修正（力量 +N、虚弱 -25%），再交给目标结算。
     *  卡牌伤害、敌人意图都走这里，这样力量/虚弱只需要在 modifier 里写一次。
     */
    void dealDamage(BaseRole& target, int amount);

    /** @brief 直接扣血，无视格挡、无视易伤。
     *
     *  中毒这类 DOT 专用通道。之所以不塞进 takeDamage 加一个 bool 参数，
     *  是因为「无视格挡」和「不吃易伤」是两个独立的规则，
     *  分成两条通道后，每条通道的行为都是确定的，不需要在调用处判断。
     */
    void loseHealth(int amount);
    void terminate() { health = 0; }

    // 格挡：受伤时先扣格挡，扣完才扣血。回合开始时由战斗流程调用 clearBlock()。
    int getBlock() const { return block; }
    int blockGain(int amount) const;
    void addBlock(int amount);
    void clearBlock() { block = 0; }

    // ---------- buff ----------

    /** @brief 施加 buff。同类 buff 一律累加层数。
     *  @param stacks 施加的层数，<= 0 时忽略。
     *  @param source 施加者，只有 linkedToSource 的 buff（缩小、紧缠）会用到。
     *                这类 buff 在施加者死亡后自动失效，不需要手动清除。
     *  @param fresh 玩家减层前刚收到的层数，首次轮末结算时免减。
     */
    void addBuff(BuffTypeEnum type, int stacks, BaseRole* source = nullptr,
                 bool fresh = false);

    // 移除整条 buff，不看层数。给「净化」类效果用。
    void removeBuff(BuffTypeEnum type);

    /** @brief 清空身上所有状态效果。
     *
     *  和 removeBuff 的区别是「全清」而不是「清某一种」。
     *  目前只有复活会用到：复活 = 重新构造，死前挂的东西一件都不带走。
     */
    void clearBuffs();

    bool hasBuff(BuffTypeEnum type) const;

    // 没有这条 buff 时返回 0，调用方不用先 hasBuff 再取。
    int getBuffStacks(BuffTypeEnum type) const;

    // 给 UI 遍历用。
    const std::vector<Buff>& getBuffs() const { return buffs; }

    /** @brief 按时机结算主动效果，由 Battle 在回合边界调用。
     *  只有 timing 匹配的 buff 会被触发，比如 TURN_START 只结算中毒。
     */
    void tickBuffs(BuffTimingEnum timing);

    /** @brief 每轮结束减一层，并把到期的 buff 移除。
     *  只有 BuffInfo::decays 为 true 的 buff 会减层。
     */
    void decayBuffs();

    // 敌人重写它返回 true；基类给默认实现，所以不是纯虚函数。
    virtual bool isEnemy() const { return false; }

    // 如果这是玩家角色，返回自身；否则返回 nullptr。
    // 基类默认“我不是玩家”，BasePlayerRole 把它重写成返回 this。
    virtual BasePlayerRole* asPlayer() { return nullptr; }
    virtual Enemy* asEnemy() { return nullptr; }

    // 纯虚：每个具体角色必须说明自己的立绘路径。
    virtual std::string getSpritePath() const = 0;
    virtual const char* getAnimationFile() const { return ""; }

   protected:
    // 只有派生类能调用。
    // protected 构造让派生类初始化身份和生命。即使构造器公开，纯虚函数仍会使基类无法单独实例化。
    // modifyIncomingDamage 只计算修正值，所以是 const。onHealthLost 可能改变阶段，必须允许写入派生类状态。
    BaseRole(RoleIdEnum id, std::string name, int maxHealth);

    /** @brief 守方修正：易伤 ×3/2。
     *  只关心「我受到的伤害」，和谁打的无关——这正是易伤该在的位置：
     *  放在这里，所有伤害来源都会自动经过，不会漏。
     *
     *  是虚函数，而且放在 protected：
     *  派生类可以覆盖它来加自己独有的受伤规则（如遗留巨像的「缓慢」），
     *  也可以在覆盖里显式调 BaseRole::modifyIncomingDamage 先拿到易伤后的值。
     *  对外仍然只暴露 takeDamage，不让调用方绕过结算流程。
     */
    virtual int modifyIncomingDamage(int amount) const;

    /** @brief 额度真正减少之后调用。默认什么都不做。
     *
     *  给「血量降到某个阈值就改变行为」的怪物用（协议巨兽的阶段二）。
     *  只在实际掉血时触发：伤害全被格挡吃掉、或者数值为 0 都不会走到这里。
     *
     *  在这里删 buff 是安全的：tickBuffs 遍历的是容器副本，
     *  所以从中毒回调里一路调到这里也不会踩迭代器。
     *  但不要在实现里做重活——它位于每一次掉血的最内层。
     */
    virtual void onHealthLost() {}

   private:
    /** @brief 攻方修正：力量 +N，虚弱 ×3/4。
     *  只关心「我打出去的伤害」，和对面有什么 buff 无关。
     */
    int modifyOutgoingDamage(int amount) const;

    // 找不到返回 nullptr。同名 buff 只会有一份，层数都记在这一份上。
    // 查找一条 buff。施加者已经倒下的「绑定型」buff 一律当作不存在，
    // 所以 hasBuff 和 getBuffStacks 都自动跟着正确。
    // 层数已经归零的 buff 同样跳过：它只是还没被回收，效果上已经没了。
    // 两个重载依靠成员函数末尾的 const 区分，仅靠返回类型不能重载。只读调用链也只能取得 const Buff*。
    Buff* findBuff(BuffTypeEnum type);
    const Buff* findBuff(BuffTypeEnum type) const;

    /** @brief 两条伤害通道共用的结算：格挡吸收 → 滑溜削减 → 扣血。
     *
     *  抽出来是为了让「哪些修正生效」只由入口函数决定：
     *  takeDamage 先过易伤再进来，takeFixedDamage 直接进来。
     *  结算里不再判断「这次该不该吃易伤」，避免以后加通道时到处打补丁。
     */
    void applyDamage(int amount);

    /** @brief 滑溜结算：有滑溜就把这次掉血压成 1 点，并消耗一层。
     *
     *  只在 applyDamage 里调用，中毒、紧缠走 loseHealth 不经过这里。
     *  @return 实际应该扣掉的生命值。
     */
    int applySlippery(int hpLoss);

    RoleIdEnum id;
    std::string name;
    int maxHealth;
    // 生命值留在 private，即使派生类也不能直接赋值绕过受伤流程。需要特殊反应时覆盖钩子即可。
    int health;
    int block;
    std::vector<Buff> buffs;  // 身上的状态效果，同类只有一份
};

// 费用是玩家才有的规则。公有继承允许玩家继续作为 BaseRole 接受伤害，同时让出牌代码明确要求能支付费用的玩家。
// asPlayer 返回 this，调用者借用原对象，改动会反映在战斗里。基类默认返回空，使用前要知道角色类别或检查结果。
// canAfford 只回答当前能否支付，故末尾加 const。spendEnergy 必须重新检查再扣费，因为预览之后余额仍可能变化。
/** @brief 我方角色：在 BaseRole 之上增加“费用”这一战斗资源。
 *
 *  和 BaseRole 放在同一个头文件里，是为了让外部只 #include "core/roles/BaseRole.h"
 *  就能同时拿到血量接口和费用接口。实现在 BasePlayerRole.cpp。
 */
class BasePlayerRole : public BaseRole {
    friend class Battle;
   public:
    // 上限是模板数据，getEnergy 是这一回合的状态。
    int getMaxEnergy() const { return maxEnergy; }
    int getEnergy() const { return energy; }

    // 够不够付得起，只看不扣。
    bool canAfford(int cost) const { return cost >= 0 && energy >= cost; }

    // 成功扣除返回 true；费用不够返回 false，并且一点不扣。
    bool spendEnergy(int cost);

    // 每回合开始时恢复满。
    void resetEnergy() { energy = maxEnergy; }

    /** @brief 获得算力。
     *  @details 不设上限：原版也没有，「旧例援引」「等价交换」这类牌
     *           就是靠临时加费做出爆发的。负数直接忽略，
     *           避免调用方写错时把费用扣成负值。
     */
    void gainEnergy(int amount) {
        if (amount > 0) {
            energy += amount;
        }
    }

    // 让基类指针能认出“我是玩家角色”，避免 dynamic_cast。
    BasePlayerRole* asPlayer() override { return this; }

   protected:
    // maxEnergy 默认 3，只有特殊角色才需要传别的值。
    // 具体玩家在初始化列表中传入初始费用。protected 只开放构造途径，private 余额仍要经过扣费接口修改。
    BasePlayerRole(RoleIdEnum id, std::string name, int maxHealth, int maxEnergy = 3);

   private:
    int maxEnergy;
    int energy;
};

/** @brief 在 [min, max] 闭区间内均匀取一个整数。怪物额度用它掷点。 */
int rollInRange(std::mt19937& random, int min, int max);

std::unique_ptr<BaseRole> createRole(RoleIdEnum id);

/** @brief 带随机源的工厂：怪物额度会在各自区间内随机。
 *
 *  需要可复现时传一个固定种子的 mt19937 进来；
 *  不传的那一版用一个静态引擎兜底。
 */
std::unique_ptr<BaseRole> createRole(RoleIdEnum id, std::mt19937& random);

#endif  // SLAY_THE_LIMIT_CORE_BASE_ROLE_H
