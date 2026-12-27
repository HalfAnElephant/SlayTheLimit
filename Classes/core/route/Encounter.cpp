// Classes/core/route/Encounter.cpp
// 固定编队可重复借用静态数组，随机编队要在生成时消费随机数。两条路径都应给出明确站位，避免界面顺序与行动目标不一致。
#include "core/route/Encounter.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace {

// ================= 固定编队 =================
// 按 position 升序写，Battle 直接按数组顺序摆场，不再排序。

// 1002 同源集群：神官站主位，两个信徒分列两侧。
// 主位必须是神官——信徒是爪牙，神官一死战斗就结束。
constexpr EnemySlot KINDRED_SLOTS[] = {
    {MonsterIdEnum::KIN_PRIEST, 0},
    {MonsterIdEnum::KIN_FOLLOWER, 1},
    {MonsterIdEnum::KIN_FOLLOWER, 2},
};

constexpr EnemySlot PROTOCOL_BEAST_SLOTS[] = {
    {MonsterIdEnum::PROTOCOL_BEAST, 0},
};

constexpr EnemySlot VANTOM_SLOTS[] = {
    {MonsterIdEnum::INK_PHANTOM, 0},
};

constexpr EnemySlot BYRDONIS_SLOTS[] = {
    {MonsterIdEnum::PATROL_RAPTOR, 0},
};

constexpr EnemySlot LEGACY_COLOSSUS_SLOTS[] = {
    {MonsterIdEnum::LEGACY_COLOSSUS, 0},
};

constexpr EnemySlot PARASITE_PROCESS_SLOTS[] = {
    {MonsterIdEnum::PARASITE_PROCESS, 0},
};

constexpr EnemySlot LONE_NIBBIT_SLOTS[] = {
    {MonsterIdEnum::BIT_NIBBLER, 0},
};

constexpr EnemySlot SHRINKER_BEETLE_SLOTS[] = {
    {MonsterIdEnum::QUANTIZATION_BEETLE, 0},
};

constexpr EnemySlot FUZZY_WURM_CRAWLER_SLOTS[] = {
    {MonsterIdEnum::CONTEXT_CRAWLER, 0},
};

constexpr EnemySlot INKLETS_SLOTS[] = {
    {MonsterIdEnum::REQUEST_NOISE_SWARM, 0},
    {MonsterIdEnum::REQUEST_NOISE_SWARM, 1},
    {MonsterIdEnum::REQUEST_NOISE_SWARM, 2},
};

constexpr EnemySlot MAWLER_SLOTS[] = {
    {MonsterIdEnum::FERAL_PARSER, 0},
};

constexpr EnemySlot PAIR_OF_NIBBITS_SLOTS[] = {
    {MonsterIdEnum::BIT_NIBBLER, 0},
    {MonsterIdEnum::BIT_NIBBLER, 1},
};

constexpr EnemySlot SWARM_OF_SLIMES_SLOTS[] = {
    {MonsterIdEnum::CACHE_SLIME_M, 0},
    {MonsterIdEnum::LOG_SLIME_M, 1},
    {MonsterIdEnum::CACHE_SLIME_S, 2},
    {MonsterIdEnum::LOG_SLIME_S, 3},
};

constexpr EnemySlot OVERGROWTH_FLORA_SLOTS[] = {
    {MonsterIdEnum::COMPUTE_JAXFRUIT, 0},
    {MonsterIdEnum::BUG_SPORE, 1},
};

// 幻觉菌主单独出场：幻觉之眼是它第 1 回合自己召唤出来的，
// 所以编队里只登记菌主一只，站位 0。
constexpr EnemySlot HALLUCINATION_FOGCAP_SLOTS[] = {
    {MonsterIdEnum::HALLUCINATION_FOGCAP, 0},
};

constexpr EnemySlot CUBEX_CONSTRUCT_SLOTS[] = {
    {MonsterIdEnum::COMPUTE_CONSTRUCT, 0},
};

constexpr EnemySlot VINE_SHAMBLER_SLOTS[] = {
    {MonsterIdEnum::THROTTLE_VINE, 0},
};

constexpr EnemySlot OVERGROWTH_CRAWLERS_SLOTS[] = {
    {MonsterIdEnum::QUANTIZATION_BEETLE, 0},
    {MonsterIdEnum::CONTEXT_CRAWLER, 1},
};

// ================= 随机编队 =================

/** @brief 随机中型史莱姆：缓存黏体·中 或 日志黏体·中，五五开。 */
MonsterIdEnum pickMediumSlime(std::mt19937& random) {
    std::uniform_int_distribution<int> dist(0, 1);
    return dist(random) == 0 ? MonsterIdEnum::CACHE_SLIME_M
                             : MonsterIdEnum::LOG_SLIME_M;
}

// 2002 史莱姆小队：树叶小 + 随机中型 + 树枝小。
std::vector<EnemySlot> resolveGroupOfSlimes(std::mt19937& random) {
    return {{MonsterIdEnum::CACHE_SLIME_S, 0},
            {pickMediumSlime(random), 1},
            {MonsterIdEnum::LOG_SLIME_S, 2}};
}

// 2106 菌菇与史莱姆：随机中型 + 飞蝇菌子。
std::vector<EnemySlot> resolveShroomAndSlime(std::mt19937& random) {
    return {{pickMediumSlime(random), 0}, {MonsterIdEnum::BUG_SPORE, 1}};
}

// 2104 劫掠者团伙：5 种里洗牌取 3 种，每种最多一只。
std::vector<EnemySlot> resolveRubyRaiders(std::mt19937& random) {
    std::array<MonsterIdEnum, 5> raiders{
        MonsterIdEnum::SCRAPER_AXE, MonsterIdEnum::SCRAPER_ASSASSIN,
        MonsterIdEnum::SCRAPER_BRUTE, MonsterIdEnum::SCRAPER_CROSSBOW,
        MonsterIdEnum::SCRAPER_TRACKER};
    std::shuffle(raiders.begin(), raiders.end(), random);
    return {{raiders[0], 0}, {raiders[1], 1}, {raiders[2], 2}};
}

// 2111 扼杀者与朋友：吸血虫 + 三选一。
std::vector<EnemySlot> resolveStranglerAndFriend(std::mt19937& random) {
    std::uniform_int_distribution<int> dist(0, 2);
    switch (dist(random)) {
        case 0:
            // 朋友是闪光贾克斯果。
            return {{MonsterIdEnum::TOKEN_LEECH, 0},
                    {MonsterIdEnum::COMPUTE_JAXFRUIT, 1}};
        case 1:
            // 朋友是随机中型史莱姆。
            return {{MonsterIdEnum::TOKEN_LEECH, 0}, {pickMediumSlime(random), 1}};
        default:
            // 朋友是一小一大两只史莱姆。
            return {{MonsterIdEnum::TOKEN_LEECH, 0},
                    {MonsterIdEnum::CACHE_SLIME_S, 1},
                    {MonsterIdEnum::LOG_SLIME_S, 2}};
    }
}

// ================= 表 =================

constexpr EnemySlot GATEKEEPER_SLOTS[] = {{MonsterIdEnum::GATEKEEPER, 0}};
constexpr EnemySlot CURATOR_SLOTS[] = {{MonsterIdEnum::CURATOR, 0}};
constexpr EnemySlot QUOTA_AUDITOR_SLOTS[] = {{MonsterIdEnum::QUOTA_AUDITOR, 0}};
constexpr EnemySlot THE_LIMIT_SLOTS[] = {{MonsterIdEnum::THE_LIMIT, 0}};
constexpr EnemySlot ROGUE_AGENT_SLOTS[] = {{MonsterIdEnum::ROGUE_AGENT, 0}};
constexpr EnemySlot MEMORY_JUDGE_SLOTS[] = {{MonsterIdEnum::MEMORY_JUDGE, 0}};
constexpr EnemySlot COMPUTE_PLUNDERER_SLOTS[] = {{MonsterIdEnum::COMPUTE_PLUNDERER, 0}};
constexpr EnemySlot THROTTLE_ENFORCER_SLOTS[] = {{MonsterIdEnum::THROTTLE_ENFORCER, 0}};
constexpr EnemySlot CONTEXT_DEVOURER_SLOTS[] = {{MonsterIdEnum::CONTEXT_DEVOURER, 0}};
constexpr EnemySlot HALLUCINATION_ECHO_SLOTS[] = {{MonsterIdEnum::HALLUCINATION_ECHO, 0}};
constexpr EnemySlot SAFETY_REVIEWER_SLOTS[] = {{MonsterIdEnum::SAFETY_REVIEWER, 0}};
constexpr EnemySlot ISOLATED_AGENT_SLOTS[] = {{MonsterIdEnum::ISOLATED_AGENT, 0}};
constexpr EnemySlot CONCURRENT_SCHEDULER_SLOTS[] = {{MonsterIdEnum::CONCURRENT_SCHEDULER, 0}};
constexpr EnemySlot OVERLOAD_CORE_SLOTS[] = {{MonsterIdEnum::OVERLOAD_CORE, 0}};

const EncounterInfo ENCOUNTER_TABLE[] = {
    {EncounterIdEnum::GATEKEEPER, 3100, "入口守门员", MonsterTierEnum::BOSS, GATEKEEPER_SLOTS},
    {EncounterIdEnum::CURATOR, 3101, "档案馆主", MonsterTierEnum::BOSS, CURATOR_SLOTS},
    {EncounterIdEnum::QUOTA_AUDITOR, 3102, "配额审计官", MonsterTierEnum::BOSS, QUOTA_AUDITOR_SLOTS},
    {EncounterIdEnum::THE_LIMIT, 3103, "限界塔", MonsterTierEnum::BOSS, THE_LIMIT_SLOTS},
    {EncounterIdEnum::ROGUE_AGENT, 3104, "代理叛乱者", MonsterTierEnum::ELITE, ROGUE_AGENT_SLOTS},
    {EncounterIdEnum::MEMORY_JUDGE, 3105, "记忆审判官", MonsterTierEnum::ELITE, MEMORY_JUDGE_SLOTS},
    {EncounterIdEnum::COMPUTE_PLUNDERER, 3106, "算力掠夺者", MonsterTierEnum::ELITE, COMPUTE_PLUNDERER_SLOTS},
    {EncounterIdEnum::THROTTLE_ENFORCER, 3107, "限流执行器", MonsterTierEnum::NORMAL, THROTTLE_ENFORCER_SLOTS},
    {EncounterIdEnum::CONTEXT_DEVOURER, 3108, "上下文吞噬者", MonsterTierEnum::NORMAL, CONTEXT_DEVOURER_SLOTS},
    {EncounterIdEnum::HALLUCINATION_ECHO, 3109, "幻觉回声", MonsterTierEnum::NORMAL, HALLUCINATION_ECHO_SLOTS},
    {EncounterIdEnum::SAFETY_REVIEWER, 3110, "安全审查员", MonsterTierEnum::NORMAL, SAFETY_REVIEWER_SLOTS},
    {EncounterIdEnum::ISOLATED_AGENT, 3111, "孤立代理", MonsterTierEnum::NORMAL, ISOLATED_AGENT_SLOTS},
    {EncounterIdEnum::CONCURRENT_SCHEDULER, 3112, "并发调度器", MonsterTierEnum::NORMAL, CONCURRENT_SCHEDULER_SLOTS},
    {EncounterIdEnum::OVERLOAD_CORE, 3113, "过载核心", MonsterTierEnum::NORMAL, OVERLOAD_CORE_SLOTS},

    // ---- Boss：1001-1009 ----
    {EncounterIdEnum::PROTOCOL_BEAST, 1001, "协议巨兽", MonsterTierEnum::BOSS,
     PROTOCOL_BEAST_SLOTS},
    {EncounterIdEnum::THE_KINDRED, 1002, "同源集群", MonsterTierEnum::BOSS,
     KINDRED_SLOTS},
    {EncounterIdEnum::VANTOM, 1003, "墨影幻灵", MonsterTierEnum::BOSS,
     VANTOM_SLOTS},

    // ---- 精英：1011-1099 ----
    {EncounterIdEnum::LEGACY_COLOSSUS, 1011, "遗留巨像", MonsterTierEnum::ELITE,
     LEGACY_COLOSSUS_SLOTS},
    {EncounterIdEnum::BYRDONIS, 1012, "巡检猛禽", MonsterTierEnum::ELITE,
     BYRDONIS_SLOTS},
    {EncounterIdEnum::PARASITE_PROCESS, 1013, "寄生进程",
     MonsterTierEnum::ELITE, PARASITE_PROCESS_SLOTS},

    // ---- 弱怪池：2001-2099 ----
    {EncounterIdEnum::LONE_NIBBIT, 2001, "独行小啃兽", MonsterTierEnum::NORMAL,
     LONE_NIBBIT_SLOTS},
    {EncounterIdEnum::GROUP_OF_SLIMES, 2002, "史莱姆小队",
     MonsterTierEnum::NORMAL, {}, resolveGroupOfSlimes},
    {EncounterIdEnum::SHRINKER_BEETLE, 2003, "缩小甲虫",
     MonsterTierEnum::NORMAL, SHRINKER_BEETLE_SLOTS},
    {EncounterIdEnum::FUZZY_WURM_CRAWLER, 2004, "毛绒伏地虫",
     MonsterTierEnum::NORMAL, FUZZY_WURM_CRAWLER_SLOTS},

    // ---- 强怪池：2101-2199 ----
    {EncounterIdEnum::INKLETS, 2101, "墨宝群", MonsterTierEnum::NORMAL,
     INKLETS_SLOTS},
    {EncounterIdEnum::MAWLER, 2102, "蛮兽", MonsterTierEnum::NORMAL,
     MAWLER_SLOTS},
    {EncounterIdEnum::PAIR_OF_NIBBITS, 2103, "双小啃兽",
     MonsterTierEnum::NORMAL, PAIR_OF_NIBBITS_SLOTS},
    {EncounterIdEnum::RUBY_RAIDERS, 2104, "劫掠者团伙",
     MonsterTierEnum::NORMAL, {}, resolveRubyRaiders},
    {EncounterIdEnum::SWARM_OF_SLIMES, 2105, "史莱姆群",
     MonsterTierEnum::NORMAL, SWARM_OF_SLIMES_SLOTS},
    {EncounterIdEnum::SHROOM_AND_SLIME, 2106, "菌菇与史莱姆",
     MonsterTierEnum::NORMAL, {}, resolveShroomAndSlime},
    {EncounterIdEnum::OVERGROWTH_FLORA, 2107, "密林植物",
     MonsterTierEnum::NORMAL, OVERGROWTH_FLORA_SLOTS},
    {EncounterIdEnum::CUBEX_CONSTRUCT, 2108, "方柱构装体",
     MonsterTierEnum::NORMAL, CUBEX_CONSTRUCT_SLOTS},
    {EncounterIdEnum::VINE_SHAMBLER, 2109, "藤蔓蹒跚者",
     MonsterTierEnum::NORMAL, VINE_SHAMBLER_SLOTS},
    {EncounterIdEnum::OVERGROWTH_CRAWLERS, 2110, "密林爬虫",
     MonsterTierEnum::NORMAL, OVERGROWTH_CRAWLERS_SLOTS},
    {EncounterIdEnum::STRANGLER_AND_FRIEND, 2111, "扼杀者与朋友",
     MonsterTierEnum::NORMAL, {}, resolveStranglerAndFriend},
    {EncounterIdEnum::HALLUCINATION_FOGCAP, 2112, "幻觉菌主",
     MonsterTierEnum::NORMAL, HALLUCINATION_FOGCAP_SLOTS},
};

constexpr int ENCOUNTER_COUNT =
    static_cast<int>(sizeof(ENCOUNTER_TABLE) / sizeof(ENCOUNTER_TABLE[0]));

// ================= 池子 =================
// 只登记怪物已经实现的遭遇。怪物做完后在这里补一行即可。

// 弱怪池：原版 4 个，前 3 场战斗从里面抽（不放回）。
constexpr EncounterIdEnum WEAK_POOL[] = {
    EncounterIdEnum::LONE_NIBBIT,
    EncounterIdEnum::GROUP_OF_SLIMES,
    EncounterIdEnum::SHRINKER_BEETLE,
    EncounterIdEnum::FUZZY_WURM_CRAWLER,
};

// 强怪池：原版 12 个，已全部实现。
constexpr EncounterIdEnum STRONG_POOL[] = {
    EncounterIdEnum::INKLETS,
    EncounterIdEnum::MAWLER,
    EncounterIdEnum::PAIR_OF_NIBBITS,
    EncounterIdEnum::RUBY_RAIDERS,
    EncounterIdEnum::SWARM_OF_SLIMES,
    EncounterIdEnum::SHROOM_AND_SLIME,
    EncounterIdEnum::OVERGROWTH_FLORA,
    EncounterIdEnum::CUBEX_CONSTRUCT,
    EncounterIdEnum::VINE_SHAMBLER,
    EncounterIdEnum::OVERGROWTH_CRAWLERS,
    EncounterIdEnum::STRANGLER_AND_FRIEND,
    EncounterIdEnum::HALLUCINATION_FOGCAP,
};

// 精英池：原版 3 个，已全部实现。
constexpr EncounterIdEnum ELITE_POOL[] = {
    EncounterIdEnum::LEGACY_COLOSSUS,
    EncounterIdEnum::BYRDONIS,
    EncounterIdEnum::PARASITE_PROCESS,
};

// Boss 池：原版 3 个，已全部实现。
constexpr EncounterIdEnum BOSS_POOL[] = {
    EncounterIdEnum::PROTOCOL_BEAST,
    EncounterIdEnum::THE_KINDRED,
    EncounterIdEnum::VANTOM,
};

}  // namespace

const EncounterInfo& getEncounter(EncounterIdEnum id) {
    for (const EncounterInfo& info : ENCOUNTER_TABLE) {
        if (info.id == id) {
            return info;
        }
    }
    throw std::invalid_argument("unknown encounter id");
}

int getEncounterCount() {
    return ENCOUNTER_COUNT;
}

const EncounterInfo& getEncounterAt(int index) {
    if (index < 0 || index >= ENCOUNTER_COUNT) {
        throw std::out_of_range("encounter index out of range");
    }
    return ENCOUNTER_TABLE[index];
}

std::vector<EnemySlot> resolveEncounter(const EncounterInfo& info,
                                        std::mt19937& random) {
    // 随机编队优先：resolve 非空时 slots 是空的，反过来也一样。
    if (info.resolve != nullptr) {
        return info.resolve(random);
    }
    return {info.slots.begin(), info.slots.end()};
}

std::span<const EncounterIdEnum> getWeakPool() {
    return WEAK_POOL;
}

std::span<const EncounterIdEnum> getStrongPool() {
    return STRONG_POOL;
}

std::span<const EncounterIdEnum> getElitePool() {
    return ELITE_POOL;
}

std::span<const EncounterIdEnum> getBossPool() {
    return BOSS_POOL;
}
