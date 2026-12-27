// Classes/core/route/Encounter.h
// 遭遇表：一个遭遇 = 一组「哪只怪、站哪」。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_H
#define SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_H

#include <random>
#include <span>
#include <vector>

#include "core/roles/enemies/MonsterId.h"

/** @brief 遭遇编号。
 *
 *  号段刻意和怪物编号错开，避免看日志时分不清是怪还是遭遇：
 *    - 1001-1009：Boss 遭遇
 *    - 1011-1099：精英遭遇
 *    - 2001-2099：弱怪池（前 3 场）
 *    - 2101-2199：强怪池（之后的普通战斗）
 */
// 遭遇编号指向整组编队。即使编队只有一只怪，也不能直接拿怪物编号代替遭遇编号。
enum class EncounterIdEnum : int {
    // 主线章节遭遇
    GATEKEEPER = 3100,  // 入口守门员
    CURATOR = 3101,  // 档案馆主
    QUOTA_AUDITOR = 3102,  // 配额审计官
    THE_LIMIT = 3103,  // 限界塔
    ROGUE_AGENT = 3104,  // 代理叛乱者
    MEMORY_JUDGE = 3105,  // 记忆审判官
    COMPUTE_PLUNDERER = 3106,  // 算力掠夺者
    THROTTLE_ENFORCER = 3107,  // 限流执行器
    CONTEXT_DEVOURER = 3108,  // 上下文吞噬者
    HALLUCINATION_ECHO = 3109,  // 幻觉回声
    SAFETY_REVIEWER = 3110,  // 安全审查员
    ISOLATED_AGENT = 3111,  // 孤立代理
    CONCURRENT_SCHEDULER = 3112,  // 并发调度器
    OVERLOAD_CORE = 3113,  // 过载核心

    // ---- Boss ----
    PROTOCOL_BEAST = 1001,  // 协议巨兽：单挑
    THE_KINDRED = 1002,     // 同源集群：同族神官 + 同族信徒 ×2
    VANTOM = 1003,          // 墨影幻灵：单挑

    // ---- 精英 ----
    LEGACY_COLOSSUS = 1011,  // 遗留巨像：单挑
    BYRDONIS = 1012,         // 巡检猛禽：单挑
    PARASITE_PROCESS = 1013,  // 寄生进程：单挑（死后召唤蠕虫进程）

    // ---- 弱怪池 ----
    LONE_NIBBIT = 2001,         // 独行小啃兽
    GROUP_OF_SLIMES = 2002,     // 史莱姆小队
    SHRINKER_BEETLE = 2003,     // 缩小甲虫
    FUZZY_WURM_CRAWLER = 2004,  // 毛绒伏地虫

    // ---- 强怪池 ----
    INKLETS = 2101,                // 墨宝群
    MAWLER = 2102,                 // 蛮兽
    PAIR_OF_NIBBITS = 2103,        // 双小啃兽
    RUBY_RAIDERS = 2104,           // 劫掠者团伙
    SWARM_OF_SLIMES = 2105,        // 史莱姆群
    SHROOM_AND_SLIME = 2106,       // 菌菇与史莱姆
    OVERGROWTH_FLORA = 2107,       // 密林植物
    CUBEX_CONSTRUCT = 2108,        // 方柱构装体
    VINE_SHAMBLER = 2109,          // 藤蔓蹒跚者
    OVERGROWTH_CRAWLERS = 2110,    // 密林爬虫
    STRANGLER_AND_FRIEND = 2111,   // 扼杀者与朋友
    HALLUCINATION_FOGCAP = 2112,   // 幻觉菌主：单挑，第 1 回合召唤幻觉之眼
};

// 一个位置和一个怪物编号共同描述编队中的一员。允许相同编号占据不同位置，生成时再分别创建有状态的敌人。
/** @brief 一个站位：哪只怪、站哪。
 *
 *  position 是给「按站位分支」的怪用的（比如蠕虫进程按站位奇偶决定起手）。
 *  同一场战斗里必须从 0 开始连续递增，不跳号——跳号会让奇偶判断算出意外结果。
 */
struct EnemySlot {
    MonsterIdEnum monster;
    int position;
};

/** @brief 随机编队生成器。
 *
 *  固定编队用 slots 表达；「随机中型史莱姆」「5 选 3」「三选一」这类
 *  组成不固定的遭遇没法用静态数组写，就挂一个函数在这里。
 *  返回的编队必须按 position 升序。
 */
using EncounterResolver = std::vector<EnemySlot> (*)(std::mt19937& random);

// 固定遭遇借用 span<const EnemySlot>，既传长度又限制修改。底层数组必须覆盖读取期，span 自己不会延长数组寿命。
// 随机遭遇通过 resolve 函数选择编队，只有生成方式不同，共用编号与难度等字段，无需再建一套继承体系。
struct EncounterInfo {
    EncounterIdEnum id;
    int code;                      // 遭遇编号，日志和 UI 用
    const char* name;              // 中文名
    MonsterTierEnum tier;          // 普通 / 精英 / Boss
    std::span<const EnemySlot> slots;  // 固定编队，按 position 升序
    EncounterResolver resolve = nullptr;  // 非空时忽略 slots，用它生成编队
};

/** @brief 按编号取遭遇。查不到说明代码写错了，直接抛异常。 */
const EncounterInfo& getEncounter(EncounterIdEnum id);

/** @brief 表里登记了多少个遭遇。 */
int getEncounterCount();

/** @brief 按表内下标取遭遇，给自检和以后的图鉴界面用。 */
const EncounterInfo& getEncounterAt(int index);

/** @brief 把遭遇解析成具体编队。
 *
 *  固定编队直接拷一份返回，随机编队调用 resolve。
 *  统一返回 vector 是为了让调用方不用分两种情况写。
 */
std::vector<EnemySlot> resolveEncounter(const EncounterInfo& info,
                                        std::mt19937& random);

// ---- 四个池子 ----
// 池子里只登记怪物已经实现的遭遇：抽到一个没有角色类的遭遇会直接抛异常，
// 比少一个遭遇更糟。怪物做完之后在这里补一行即可。
std::span<const EncounterIdEnum> getWeakPool();
std::span<const EncounterIdEnum> getStrongPool();
std::span<const EncounterIdEnum> getElitePool();
std::span<const EncounterIdEnum> getBossPool();

#endif  // SLAY_THE_LIMIT_CORE_ROUTE_ENCOUNTER_H
