// Classes/core/roles/BaseRole.cpp
// 工厂把角色编号映射为具体对象，调用者持有统一的基类指针。构造时选择类型，之后通过虚函数决定行为，两步分别解决创建与使用的问题。
#include "core/roles/BaseRole.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

// 工厂是唯一需要认识所有具体角色的地方。
// 第一章：请求入口
#include "core/roles/enemies/prompt_gateway/BitNibblerRole.h"
#include "core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.h"
#include "core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.h"
#include "core/roles/enemies/prompt_gateway/ComputeConstructRole.h"
#include "core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.h"
#include "core/roles/enemies/prompt_gateway/ContextCrawlerRole.h"
#include "core/roles/enemies/prompt_gateway/BugSporeRole.h"
#include "core/roles/enemies/prompt_gateway/FeralParserRole.h"
#include "core/roles/enemies/prompt_gateway/GatekeeperRole.h"
#include "core/roles/enemies/prompt_gateway/HallucinationEyeRole.h"
#include "core/roles/enemies/prompt_gateway/HallucinationFogcapRole.h"
#include "core/roles/enemies/prompt_gateway/InkPhantomRole.h"
#include "core/roles/enemies/prompt_gateway/KinFollowerRole.h"
#include "core/roles/enemies/prompt_gateway/KinPriestRole.h"
#include "core/roles/enemies/prompt_gateway/LegacyColossusRole.h"
#include "core/roles/enemies/prompt_gateway/LogSlimeMediumRole.h"
#include "core/roles/enemies/prompt_gateway/LogSlimeSmallRole.h"
#include "core/roles/enemies/prompt_gateway/MiniAgentRole.h"
#include "core/roles/enemies/prompt_gateway/PatrolRaptorRole.h"
#include "core/roles/enemies/prompt_gateway/ParasiteProcessRole.h"
#include "core/roles/enemies/prompt_gateway/ProtocolBeastRole.h"
#include "core/roles/enemies/prompt_gateway/QuantizationBeetleRole.h"
#include "core/roles/enemies/prompt_gateway/RequestNoiseSwarmRole.h"
#include "core/roles/enemies/prompt_gateway/RogueAgentRole.h"
#include "core/roles/enemies/prompt_gateway/ScraperAssassinRole.h"
#include "core/roles/enemies/prompt_gateway/ScraperAxeRole.h"
#include "core/roles/enemies/prompt_gateway/ScraperBruteRole.h"
#include "core/roles/enemies/prompt_gateway/ScraperCrossbowRole.h"
#include "core/roles/enemies/prompt_gateway/ScraperTrackerRole.h"
#include "core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.h"
#include "core/roles/enemies/prompt_gateway/ThrottleVineRole.h"
#include "core/roles/enemies/prompt_gateway/TokenLeechRole.h"
#include "core/roles/enemies/prompt_gateway/WrigglerProcessRole.h"
// 第二章：上下文档案库
#include "core/roles/enemies/context_archive/ContextDevourerRole.h"
#include "core/roles/enemies/context_archive/CuratorRole.h"
#include "core/roles/enemies/context_archive/HallucinationEchoRole.h"
#include "core/roles/enemies/context_archive/MemoryJudgeRole.h"
#include "core/roles/enemies/context_archive/SafetyReviewerRole.h"
// 第三章：算力熔炉
#include "core/roles/enemies/compute_furnace/ComputePlundererRole.h"
#include "core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.h"
#include "core/roles/enemies/compute_furnace/IsolatedAgentRole.h"
#include "core/roles/enemies/compute_furnace/OverloadCoreRole.h"
#include "core/roles/enemies/compute_furnace/QuotaAuditorRole.h"
// 终章：根内核
#include "core/roles/enemies/root_kernel/TheLimitRole.h"
#include "core/roles/playerroles/ClaudeRole.h"
#include "core/roles/playerroles/DeepSeekRole.h"
#include "core/roles/playerroles/GPTRole.h"

BaseRole::BaseRole(RoleIdEnum id, std::string name, int maxHealth)
    : id(id),
      name(std::move(name)),
      maxHealth(maxHealth),
      health(maxHealth),
      block(0) {}

void BaseRole::takeDamage(int amount) {
    // 先过守方修正：易伤在这里把伤害放大，然后才轮到格挡吸收。
    // 顺序很重要——先放大再减格挡，易伤才会让格挡变得更不值钱。
    applyDamage(modifyIncomingDamage(amount));
}

void BaseRole::takeFixedDamage(int amount) {
    // 固定伤害不过易伤，其余和常规伤害一样。
    // 单独开一个入口，而不是给 takeDamage 加一个 bool 参数：
    // 调用处写 takeFixedDamage(3) 一眼就能看出「这 3 点不会被放大」，
    // 而 takeDamage(3, false) 要回去查参数含义。
    applyDamage(amount);
}

void BaseRole::applyDamage(int amount) {
    if (amount <= 0)
        return;
    // 先由格挡吸收，剩下的部分才扣血。
    const int absorbed = std::min(block, amount);
    block -= absorbed;
    const int hpLoss = amount - absorbed;
    if (hpLoss <= 0)
        return;  // 全被格挡吃掉，没有失去生命，不消耗滑溜
    if (Buff* buffer = findBuff(BuffTypeEnum::BUFFER)) { buffer->decay(); return; }
    health -= applySlippery(hpLoss);
    if (health < 0)
        health = 0;  // 不允许负数血量

    // 掉完血再通知。放在这里而不是 takeDamage 里，
    // 是因为 takeFixedDamage（荆棘、固定伤害）也走这条路，
    // 阈值判定不该区分伤害从哪来。
    onHealthLost();
}

int BaseRole::applySlippery(int hpLoss) {
    if (hpLoss <= 0)
        return hpLoss;
    if (!hasBuff(BuffTypeEnum::SLIPPERY))
        return hpLoss;
    // 滑溜不是按回合消耗的，而是「用一次减一层」，
    // 所以这里直接改层数，不依赖 decayBuffs。
    if (Buff* buff = findBuff(BuffTypeEnum::SLIPPERY)) {
        buff->decay();
    }
    // 无论原本该掉多少，这一下只掉 1 点。
    return 1;
}

void BaseRole::addBlock(int amount) {
    block += blockGain(amount);
}

int BaseRole::blockGain(int amount) const {
    if (amount <= 0) return 0;
    // 敏捷只加在「获得格挡」这一步，不加在已有格挡上，
    // 所以同一个回合里连续加两次格挡会吃到两次敏捷，这是预期行为。
    int result = amount + getBuffStacks(BuffTypeEnum::DEXTERITY);
    if (hasBuff(BuffTypeEnum::FRAIL)) {
        // 脆弱 -25%。和敏捷的顺序是「先加敏捷再打折」，
        // 否则 3 点格挡配 1 点敏捷会先被 0.75 打成 2 点再 +1，数值更碎。
        result = result * 3 / 4;
    }
    return result;
}

void BaseRole::loseHealth(int amount) {
    if (amount <= 0)
        return;
    if (Buff* buffer = findBuff(BuffTypeEnum::BUFFER)) { buffer->decay(); return; }
    // 不查格挡、不查易伤：DOT 走的是另一条通道。
    health -= amount;
    if (health < 0)
        health = 0;

    // 中毒、紧缠这类掉血同样可能把怪物推过阶段阈值，所以也要通知。
    onHealthLost();
}

void BaseRole::dealDamage(BaseRole& target, int amount) {
    // 第一步：攻方修正（力量、虚弱）。
    const int outgoing = modifyOutgoingDamage(amount);
    if (outgoing <= 0)
        return;

    // 第二步：交给目标结算（易伤、格挡）。
    target.takeDamage(outgoing);

    // 第三步：荆棘反伤。
    // 注意这里调的是 takeFixedDamage 而不是 dealDamage，所以反伤
    //   （a）不会再过一遍攻方修正——反伤是固定值，不涨力量；
    //   （b）不会吃守方的易伤——被打的人身上有易伤，反伤也不会变成 1.5 倍。
    // 也不会再触发对方的荆棘，两个都有荆棘的单位不会互相弹到死循环。
    const int thorns = target.getBuffStacks(BuffTypeEnum::THORNS);
    if (thorns > 0) {
        takeFixedDamage(thorns);
    }
}

int BaseRole::modifyOutgoingDamage(int amount) const {
    if (amount <= 0)
        return 0;
    // 顺序按原版：先加力量，再乘缩小的 0.7，最后乘虚弱的 0.75。
    int result = amount + getBuffStacks(BuffTypeEnum::STRENGTH);
    if (hasBuff(BuffTypeEnum::SHRINK)) {
        // 缩小 -30%。和虚弱是乘算关系，不是把百分比相加：
        // 两个同时存在时是 ×0.7 ×0.75 = ×0.525，而不是 -55%。
        result = result * 7 / 10;
    }
    if (hasBuff(BuffTypeEnum::WEAK)) {
        // 虚弱 -25%。整数除法向下取整：8 → 6，5 → 3。
        result = result * 3 / 4;
    }
    return result < 0 ? 0 : result;
}

int BaseRole::modifyIncomingDamage(int amount) const {
    if (amount <= 0)
        return 0;
    if (hasBuff(BuffTypeEnum::VULNERABLE)) {
        // 易伤 +50%。只看有没有，不看层数：3 层易伤依然是 +50%，
        // 层数只决定这个效果还能持续几轮。
        return amount * 3 / 2;
    }
    return amount;
}

namespace {

/** @brief 这条 buff 是否已经「失效」——施加者倒下，且它绑定了施加者。
 *
 *  缩小、紧缠这类状态没有持续回合，只跟着施加者的死活走。
 *  这里用惰性判定而不是在 Battle 里做死亡回调，是因为
 *  「谁死了」这件事不需要额外传进战场，查询的时候顺手看一眼就够。
 */
bool isOrphaned(const Buff& buff) {
    const BuffInfo& info = getBuffInfo(buff.getType());
    return info.linkedToSource && buff.getSource() != nullptr &&
           !buff.getSource()->isAlive();
}

}  // namespace

Buff* BaseRole::findBuff(BuffTypeEnum type) {
    for (Buff& buff : buffs) {
        if (buff.getType() != type)
            continue;
        if (buff.isExpired())
            continue;  // 0 层等于已经没了，只是还没被回收
        if (isOrphaned(buff))
            continue;  // 施加者已经倒下，这条当不存在
        return &buff;
    }
    return nullptr;
}

const Buff* BaseRole::findBuff(BuffTypeEnum type) const {
    for (const Buff& buff : buffs) {
        if (buff.getType() != type)
            continue;
        if (buff.isExpired())
            continue;
        if (isOrphaned(buff))
            continue;
        return &buff;
    }
    return nullptr;
}

void BaseRole::addBuff(BuffTypeEnum type, int stacks, BaseRole* source, bool fresh) {
    if (stacks <= 0)
        return;

    // 人工制品：挡下一次负面状态，然后自己掉一层。
    // 放在最前面，是因为被挡下的状态连「施加者」都不该记——
    // 缩小这类绑定来源的 buff 一旦记下来源，后面就得处理「来源已死」的分支。
    // 只拦 debuff，所以自己给自己加力量、格挡都不受影响。
    // 一次上多层也只挡一次：addBuff(VULNERABLE, 3) 整条被吞掉。
    if (isDebuffBuff(type) && hasBuff(BuffTypeEnum::ARTIFACT)) {
        findBuff(BuffTypeEnum::ARTIFACT)->decay();
        return;
    }

    // 同类 buff 只保留一份，层数记在这一份上。
    // 易伤 2 层 + 再上 1 层 = 3 层（持续时间变长，强度不变）。
    if (Buff* existing = findBuff(type)) {
        existing->addStacks(stacks, fresh);
        // 来源换成最后施加的那只：两只量化甲虫先后上缩小，
        // 前一只死了不该解除后一只挂着的状态。
        existing->setSource(source);
        return;
    }
    buffs.emplace_back(type, stacks, source, fresh);
}

void BaseRole::removeBuff(BuffTypeEnum type) {
    buffs.erase(std::remove_if(buffs.begin(), buffs.end(),
                               [type](const Buff& buff) {
                                   return buff.getType() == type;
                               }),
                buffs.end());
}

void BaseRole::clearBuffs() {
    // 直接清空容器就够了：Buff 不持有任何需要手动释放的资源，
    // 施加者指针只是观察者，不会因为这里 clear 而受影响。
    buffs.clear();
}

bool BaseRole::hasBuff(BuffTypeEnum type) const {
    return findBuff(type) != nullptr;
}

int BaseRole::getBuffStacks(BuffTypeEnum type) const {
    const Buff* buff = findBuff(type);
    return buff == nullptr ? 0 : buff->getStacks();
}

void BaseRole::tickBuffs(BuffTimingEnum timing) {
    // 先拷贝一份再遍历。目前中毒只改血量、不动容器，
    // 但以后可能出现「触发时移除自身」的 buff，拷贝能避免迭代器失效。
    const std::vector<Buff> snapshot = buffs;
    for (const Buff& buff : snapshot) {
        // 施加者已经倒下，这条状态立刻失效。
        // 查询层（findBuff）早就是这么处理的，触发层也必须一致，
        // 否则会出现「打死施加者，当回合结束还挨它一下」——紧缠就是这种情况：
        // 玩家在自己回合打死吸血虫，tickBuffs 早于 decayBuffs 执行，
        // 不跳过就会白掉一次血。
        if (isOrphaned(buff)) continue;
        if (getBuffInfo(buff.getType()).timing == timing) {
            buff.trigger(*this);
        }
    }
}

void BaseRole::decayBuffs() {
    // 先把施加者已经倒下的 buff 真正删掉。
    // 查询层（findBuff）已经把它们当成不存在了，这里只是回收内存，
    // 顺带让 UI 最多只多显示一个回合。
    buffs.erase(std::remove_if(buffs.begin(), buffs.end(), isOrphaned),
                buffs.end());

    // 只减「有时限」的 buff，力量和敏捷这类永久 buff 层数不动。
    for (Buff& buff : buffs) {
        if (getBuffInfo(buff.getType()).decays) {
            buff.decayAtTurnEnd();
        }
    }
    // 减到 0 的移除。这里用 remove_if + erase，是 C++ 里删除元素的惯用写法。
    buffs.erase(std::remove_if(buffs.begin(), buffs.end(),
                               [](const Buff& buff) {
                                   return buff.isExpired();
                               }),
                buffs.end());
}

void BaseRole::heal(int amount) {
    if (amount <= 0)
        return;
    health += amount;
    if (health > maxHealth)
        health = maxHealth;  // 不能超过上限
}

int rollInRange(std::mt19937& random, int min, int max) {
    if (min > max) {
        std::swap(min, max);
    }
    std::uniform_int_distribution<int> dist(min, max);
    return dist(random);
}

std::unique_ptr<BaseRole> createRole(RoleIdEnum id) {
    // 没传随机源时用一个静态引擎兜底，
    // 保证「额度在区间内随机」这条规则对现有调用方也生效。
    static std::mt19937 fallback{std::random_device{}()};
    return createRole(id, fallback);
}

std::unique_ptr<BaseRole> createRole(RoleIdEnum id, std::mt19937& random) {
    switch (id) {
        case RoleIdEnum::DEEP_SEEK:
            return std::make_unique<DeepSeekRole>();
        case RoleIdEnum::GPT:
            return std::make_unique<GPTRole>();
        case RoleIdEnum::CLAUDE:
            return std::make_unique<ClaudeRole>();
        case RoleIdEnum::ENEMY:
            throw std::invalid_argument("generic enemy has no battle implementation");
        case RoleIdEnum::BIT_NIBBLER:
            return std::make_unique<BitNibblerRole>(
                rollInRange(random, BitNibblerRole::MIN_MAX_HEALTH,
                            BitNibblerRole::MAX_MAX_HEALTH));
        case RoleIdEnum::CACHE_SLIME_S:
            return std::make_unique<CacheSlimeSmallRole>(
                rollInRange(random, CacheSlimeSmallRole::MIN_MAX_HEALTH,
                            CacheSlimeSmallRole::MAX_MAX_HEALTH));
        case RoleIdEnum::CACHE_SLIME_M:
            return std::make_unique<CacheSlimeMediumRole>(
                rollInRange(random, CacheSlimeMediumRole::MIN_MAX_HEALTH,
                            CacheSlimeMediumRole::MAX_MAX_HEALTH));
        case RoleIdEnum::LOG_SLIME_S:
            return std::make_unique<LogSlimeSmallRole>(
                rollInRange(random, LogSlimeSmallRole::MIN_MAX_HEALTH,
                            LogSlimeSmallRole::MAX_MAX_HEALTH));
        case RoleIdEnum::LOG_SLIME_M:
            return std::make_unique<LogSlimeMediumRole>(
                rollInRange(random, LogSlimeMediumRole::MIN_MAX_HEALTH,
                            LogSlimeMediumRole::MAX_MAX_HEALTH));
        case RoleIdEnum::QUANTIZATION_BEETLE:
            return std::make_unique<QuantizationBeetleRole>(
                rollInRange(random, QuantizationBeetleRole::MIN_MAX_HEALTH,
                            QuantizationBeetleRole::MAX_MAX_HEALTH));
        case RoleIdEnum::CONTEXT_CRAWLER:
            return std::make_unique<ContextCrawlerRole>(
                rollInRange(random, ContextCrawlerRole::MIN_MAX_HEALTH,
                            ContextCrawlerRole::MAX_MAX_HEALTH));
        case RoleIdEnum::REQUEST_NOISE_SWARM:
            return std::make_unique<RequestNoiseSwarmRole>(
                rollInRange(random, RequestNoiseSwarmRole::MIN_MAX_HEALTH,
                            RequestNoiseSwarmRole::MAX_MAX_HEALTH));
        case RoleIdEnum::BUG_SPORE:
            return std::make_unique<BugSporeRole>(
                rollInRange(random, BugSporeRole::MIN_MAX_HEALTH,
                            BugSporeRole::MAX_MAX_HEALTH));
        case RoleIdEnum::HALLUCINATION_FOGCAP:
            // 血量固定，不掷点：Boss 级战斗要能复现。
            return std::make_unique<HallucinationFogcapRole>();
        case RoleIdEnum::HALLUCINATION_EYE:
            // 爪牙，血量同样固定。
            return std::make_unique<HallucinationEyeRole>();
        case RoleIdEnum::FERAL_PARSER:
            return std::make_unique<FeralParserRole>(
                rollInRange(random, FeralParserRole::MIN_MAX_HEALTH,
                            FeralParserRole::MAX_MAX_HEALTH));
        case RoleIdEnum::COMPUTE_JAXFRUIT:
            return std::make_unique<ComputeJaxfruitRole>(
                rollInRange(random, ComputeJaxfruitRole::MIN_MAX_HEALTH,
                            ComputeJaxfruitRole::MAX_MAX_HEALTH));
        case RoleIdEnum::TOKEN_LEECH:
            return std::make_unique<TokenLeechRole>(
                rollInRange(random, TokenLeechRole::MIN_MAX_HEALTH,
                            TokenLeechRole::MAX_MAX_HEALTH));
        case RoleIdEnum::THROTTLE_VINE:
            // 血量是固定的 61，没有区间，所以不走 rollInRange。
            return std::make_unique<ThrottleVineRole>(
                ThrottleVineRole::MAX_HEALTH);
        case RoleIdEnum::COMPUTE_CONSTRUCT:
            return std::make_unique<ComputeConstructRole>(
                rollInRange(random, ComputeConstructRole::MIN_MAX_HEALTH,
                            ComputeConstructRole::MAX_MAX_HEALTH));
        case RoleIdEnum::SCRAPER_AXE:
            return std::make_unique<ScraperAxeRole>(
                rollInRange(random, ScraperAxeRole::MIN_MAX_HEALTH,
                            ScraperAxeRole::MAX_MAX_HEALTH));
        case RoleIdEnum::SCRAPER_ASSASSIN:
            return std::make_unique<ScraperAssassinRole>(
                rollInRange(random, ScraperAssassinRole::MIN_MAX_HEALTH,
                            ScraperAssassinRole::MAX_MAX_HEALTH));
        case RoleIdEnum::SCRAPER_BRUTE:
            return std::make_unique<ScraperBruteRole>(
                rollInRange(random, ScraperBruteRole::MIN_MAX_HEALTH,
                            ScraperBruteRole::MAX_MAX_HEALTH));
        case RoleIdEnum::SCRAPER_CROSSBOW:
            return std::make_unique<ScraperCrossbowRole>(
                rollInRange(random, ScraperCrossbowRole::MIN_MAX_HEALTH,
                            ScraperCrossbowRole::MAX_MAX_HEALTH));
        case RoleIdEnum::SCRAPER_TRACKER:
            return std::make_unique<ScraperTrackerRole>(
                rollInRange(random, ScraperTrackerRole::MIN_MAX_HEALTH,
                            ScraperTrackerRole::MAX_MAX_HEALTH));
        case RoleIdEnum::WRIGGLER_PROCESS:
            return std::make_unique<WrigglerProcessRole>(
                rollInRange(random, WrigglerProcessRole::MIN_MAX_HEALTH,
                            WrigglerProcessRole::MAX_MAX_HEALTH));
        case RoleIdEnum::KIN_FOLLOWER:
            return std::make_unique<KinFollowerRole>(
                rollInRange(random, KinFollowerRole::MIN_MAX_HEALTH,
                            KinFollowerRole::MAX_MAX_HEALTH));
        case RoleIdEnum::THROTTLE_ENFORCER:
            // 第一章普通怪，额度固定 42。
            return std::make_unique<ThrottleEnforcerRole>();
        case RoleIdEnum::MINI_AGENT:
            // 代理叛乱者召唤的爪牙，额度固定 12。
            return std::make_unique<MiniAgentRole>();
        case RoleIdEnum::ROGUE_AGENT:
            // 第一章精英，额度固定 95。
            return std::make_unique<RogueAgentRole>();
        case RoleIdEnum::LEGACY_COLOSSUS:
            // 血量固定 127，不掷点：设计稿写死，精英战要能复现。
            return std::make_unique<LegacyColossusRole>();
        case RoleIdEnum::PATROL_RAPTOR:
            return std::make_unique<PatrolRaptorRole>(
                rollInRange(random, PatrolRaptorRole::MIN_MAX_HEALTH,
                            PatrolRaptorRole::MAX_MAX_HEALTH));
        case RoleIdEnum::PARASITE_PROCESS:
            return std::make_unique<ParasiteProcessRole>(
                rollInRange(random, ParasiteProcessRole::MIN_MAX_HEALTH,
                            ParasiteProcessRole::MAX_MAX_HEALTH));
        case RoleIdEnum::PROTOCOL_BEAST:
            // Boss 血量固定 252，不掷点：这样同一场 Boss 战可以复现。
            return std::make_unique<ProtocolBeastRole>();
        case RoleIdEnum::KIN_PRIEST:
            // Boss 血量固定，不掷点：这样同一场 Boss 战可以复现。
            return std::make_unique<KinPriestRole>(KinPriestRole::MAX_HEALTH);
        case RoleIdEnum::INK_PHANTOM:
            // Boss 血量固定，不掷点：这样同一场 Boss 战可以复现。
            return std::make_unique<InkPhantomRole>(
                InkPhantomRole::MAX_HEALTH);
        case RoleIdEnum::GATEKEEPER:
            // 第一章 Boss，额度固定 150，不掷点。
            return std::make_unique<GatekeeperRole>();
        case RoleIdEnum::CURATOR:
            // 第二章 Boss，额度固定 210。
            return std::make_unique<CuratorRole>();
        case RoleIdEnum::MEMORY_JUDGE:
            // 第二章精英，额度固定 110。
            return std::make_unique<MemoryJudgeRole>();
        case RoleIdEnum::CONTEXT_DEVOURER:
            return std::make_unique<ContextDevourerRole>();
        case RoleIdEnum::HALLUCINATION_ECHO:
            return std::make_unique<HallucinationEchoRole>();
        case RoleIdEnum::SAFETY_REVIEWER:
            return std::make_unique<SafetyReviewerRole>();
        case RoleIdEnum::QUOTA_AUDITOR:
            // 第三章 Boss，额度固定 210。
            return std::make_unique<QuotaAuditorRole>();
        case RoleIdEnum::COMPUTE_PLUNDERER:
            // 第三章精英，额度固定 125。
            return std::make_unique<ComputePlundererRole>();
        case RoleIdEnum::ISOLATED_AGENT:
            return std::make_unique<IsolatedAgentRole>();
        case RoleIdEnum::CONCURRENT_SCHEDULER:
            return std::make_unique<ConcurrentSchedulerRole>();
        case RoleIdEnum::OVERLOAD_CORE:
            return std::make_unique<OverloadCoreRole>();
        case RoleIdEnum::THE_LIMIT:
            // 终章 Boss，额度固定 285。
            return std::make_unique<TheLimitRole>();
    }
    throw std::invalid_argument("unknown role ID");
}

RoleIdEnum toRoleId(MonsterIdEnum monsterId) {
    // 两套枚举的数值一一对应，直接转。
    // 这里不做校验：查不到对应角色时，createRole 会抛「unknown role ID」，
    // 报错位置比在这里静默返回一个兜底值更好定位。
    return static_cast<RoleIdEnum>(static_cast<int>(monsterId));
}
