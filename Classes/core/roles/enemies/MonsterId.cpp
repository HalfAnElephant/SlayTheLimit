// Classes/core/roles/enemies/MonsterId.cpp
// 编号与显示资料集中映射。改名只涉及描述内容，改变编号则还要检查遭遇表和旧存档中的引用。
#include "core/roles/enemies/MonsterId.h"

#include <stdexcept>

namespace {

// 整张表按编号升序排列，方便人眼核对号段有没有漏。
// 加怪物时：先在 MonsterIdEnum 里加枚举值，再在这里补一行。
const MonsterInfo MONSTER_TABLE[] = {
    // ---- Boss：1001-1009 ----
    {MonsterIdEnum::PROTOCOL_BEAST, 1001, "协议巨兽", "Protocol Beast",
     MonsterTierEnum::BOSS, false},
    {MonsterIdEnum::KIN_PRIEST, 1002, "同族神官", "Kin Priest",
     MonsterTierEnum::BOSS, false},
    {MonsterIdEnum::INK_PHANTOM, 1003, "墨影幻灵", "Ink Phantom",
     MonsterTierEnum::BOSS, false},

    // ---- 精英：1011-1099 ----
    {MonsterIdEnum::LEGACY_COLOSSUS, 1011, "遗留巨像", "Legacy Colossus",
     MonsterTierEnum::ELITE, false},
    {MonsterIdEnum::PATROL_RAPTOR, 1012, "巡检猛禽", "Patrol Raptor",
     MonsterTierEnum::ELITE, false},
    {MonsterIdEnum::PARASITE_PROCESS, 1013, "寄生进程", "Parasite Process",
     MonsterTierEnum::ELITE, false},

    // ---- 小怪：1111-1999 ----
    {MonsterIdEnum::BIT_NIBBLER, 1111, "比特啃咬虫", "Bit Nibbler",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::CACHE_SLIME_S, 1121, "缓存黏体·小", "Cache Slime S",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::CACHE_SLIME_M, 1122, "缓存黏体·中", "Cache Slime M",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::LOG_SLIME_S, 1123, "日志黏体·小", "Log Slime S",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::LOG_SLIME_M, 1124, "日志黏体·中", "Log Slime M",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::QUANTIZATION_BEETLE, 1131, "量化甲虫", "Quantization Beetle",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::CONTEXT_CRAWLER, 1141, "上下文蠕虫", "Context Crawler",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::REQUEST_NOISE_SWARM, 1151, "请求噪声团", "Request Noise Swarm",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::BUG_SPORE, 1161, "缺陷孢子", "Bug Spore",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::HALLUCINATION_FOGCAP, 1171, "幻觉菌主", "Hallucination Fogcap",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::HALLUCINATION_EYE, 1172, "幻觉之眼", "Hallucination Eye",
     MonsterTierEnum::NORMAL, true},
    {MonsterIdEnum::FERAL_PARSER, 1181, "原始解析兽", "Feral Parser",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::COMPUTE_JAXFRUIT, 1191, "算力果实", "Compute Jaxfruit",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::TOKEN_LEECH, 1201, "Token 吸血虫", "Token Leech",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::THROTTLE_VINE, 1211, "限流藤蔓", "Throttle Vine",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::COMPUTE_CONSTRUCT, 1221, "算力构装体", "Compute Construct",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SCRAPER_AXE, 1231, "抓取斧手", "Scraper Axe",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SCRAPER_ASSASSIN, 1232, "抓取刺客", "Scraper Assassin",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SCRAPER_BRUTE, 1233, "抓取暴徒", "Scraper Brute",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SCRAPER_CROSSBOW, 1234, "抓取弩手", "Scraper Crossbow",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SCRAPER_TRACKER, 1235, "抓取追踪手", "Scraper Tracker",
     MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::WRIGGLER_PROCESS, 1241, "蠕虫进程", "Wriggler Process",
     MonsterTierEnum::NORMAL, false},
    // 爪牙：只跟着「同源集群」出场，不单独构成遭遇。
    {MonsterIdEnum::KIN_FOLLOWER, 1251, "同族信徒", "Kin Follower",
     MonsterTierEnum::NORMAL, true},
    {MonsterIdEnum::GATEKEEPER, 1004, "入口守门员", "The Gatekeeper", MonsterTierEnum::BOSS, false},
    {MonsterIdEnum::MINI_AGENT, 1271, "小型代理", "Mini Agent", MonsterTierEnum::NORMAL, true},
    {MonsterIdEnum::ROGUE_AGENT, 1014, "代理叛乱者", "Rogue Agent", MonsterTierEnum::ELITE, false},
    {MonsterIdEnum::THROTTLE_ENFORCER, 1261, "限流执行器", "Throttle Enforcer", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::CURATOR, 2001, "档案馆主", "The Curator", MonsterTierEnum::BOSS, false},
    {MonsterIdEnum::MEMORY_JUDGE, 2011, "记忆审判官", "Memory Judge", MonsterTierEnum::ELITE, false},
    {MonsterIdEnum::CONTEXT_DEVOURER, 2111, "上下文吞噬者", "Context Devourer", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::HALLUCINATION_ECHO, 2121, "幻觉回声", "Hallucination Echo", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::SAFETY_REVIEWER, 2131, "安全审查员", "Safety Reviewer", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::QUOTA_AUDITOR, 3001, "配额审计官", "Quota Auditor", MonsterTierEnum::BOSS, false},
    {MonsterIdEnum::COMPUTE_PLUNDERER, 3011, "算力掠夺者", "Compute Plunderer", MonsterTierEnum::ELITE, false},
    {MonsterIdEnum::ISOLATED_AGENT, 3111, "孤立代理", "Isolated Agent", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::CONCURRENT_SCHEDULER, 3121, "并发调度器", "Concurrent Scheduler", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::OVERLOAD_CORE, 3131, "过载核心", "Overload Core", MonsterTierEnum::NORMAL, false},
    {MonsterIdEnum::THE_LIMIT, 4001, "限界塔", "The Limit", MonsterTierEnum::BOSS, false},
};

constexpr int MONSTER_COUNT = static_cast<int>(sizeof(MONSTER_TABLE) / sizeof(MONSTER_TABLE[0]));

}  // namespace

const MonsterInfo& getMonsterInfo(MonsterIdEnum id) {
    for (const MonsterInfo& info : MONSTER_TABLE) {
        if (info.id == id) {
            return info;
        }
    }
    throw std::invalid_argument("unknown monster id");
}

int getMonsterCount() {
    return MONSTER_COUNT;
}

const MonsterInfo& getMonsterAt(int index) {
    if (index < 0 || index >= MONSTER_COUNT) {
        throw std::out_of_range("monster index out of range");
    }
    return MONSTER_TABLE[index];
}

bool isKnownMonsterCode(int code) {
    for (const MonsterInfo& info : MONSTER_TABLE) {
        if (info.code == code) {
            return true;
        }
    }
    return false;
}

const MonsterInfo& getMonsterInfoByCode(int code) {
    for (const MonsterInfo& info : MONSTER_TABLE) {
        if (info.code == code) {
            return info;
        }
    }
    throw std::invalid_argument("unknown monster code");
}

MonsterTierEnum getTierOfCode(int code) {
    const int chapter = code / 1000;
    if (chapter < 1 || chapter > 4) throw std::invalid_argument("invalid chapter");
    code = 1000 + code % 1000;
    // 号段是硬约定，写死在函数里而不是查表：
    // 这样表填错了（比如把小怪标成 Boss）能被自检抓出来。
    if (code >= 1001 && code <= 1009) {
        return MonsterTierEnum::BOSS;
    }
    if (code >= 1011 && code <= 1099) {
        return MonsterTierEnum::ELITE;
    }
    if (code >= 1111 && code <= 1999) {
        return MonsterTierEnum::NORMAL;
    }
    throw std::invalid_argument("monster code out of range");
}
