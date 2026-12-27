// Classes/core/roles/enemies/MonsterId.h
// 怪物编号与静态资料。运算层文件：本文件不允许 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_MONSTER_ID_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_MONSTER_ID_H

/** @brief 怪物编号。四位十进制，直接把编号写成枚举值。
 *
 *  编号规则（首位 1 表示第一张地图「噪声密林」）：
 *    - 1001-1009：Boss
 *    - 1011-1099：精英
 *    - 1111-1999：小怪
 *
 *  小怪按「家族」每 10 个一块：块内个位 1、2、3 表示同一家族的变种。
 *  这样以后给某个家族加变种时，在块内往后追加即可，已有编号一个都不用动。
 */
// 怪物编号只涵盖敌方种类，传入编队时能排除玩家编号。需要统一创建角色时再显式映射。
enum class MonsterIdEnum : int {
    // ---- Boss：1001-1009 ----
    PROTOCOL_BEAST = 1001,  // 协议巨兽
    KIN_PRIEST = 1002,      // 同族神官（「同源集群」遭遇的主位）
    INK_PHANTOM = 1003,     // 墨影幻灵

    // ---- 精英：1011-1099 ----
    LEGACY_COLOSSUS = 1011,   // 遗留巨像
    PATROL_RAPTOR = 1012,     // 巡检猛禽
    PARASITE_PROCESS = 1013,  // 寄生进程

    // ---- 小怪：1111-1999 ----
    BIT_NIBBLER = 1111,          // 比特啃咬虫
    CACHE_SLIME_S = 1121,        // 缓存黏体·小
    CACHE_SLIME_M = 1122,        // 缓存黏体·中
    LOG_SLIME_S = 1123,          // 日志黏体·小
    LOG_SLIME_M = 1124,          // 日志黏体·中
    QUANTIZATION_BEETLE = 1131,  // 量化甲虫
    CONTEXT_CRAWLER = 1141,      // 上下文蠕虫
    REQUEST_NOISE_SWARM = 1151,  // 请求噪声团
    BUG_SPORE = 1161,            // 缺陷孢子
    HALLUCINATION_FOGCAP = 1171, // 幻觉菌主
    HALLUCINATION_EYE = 1172,    // 幻觉之眼（爪牙）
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
    KIN_FOLLOWER = 1251,         // 同族信徒（爪牙，不单独构成遭遇）
    GATEKEEPER = 1004,  // 入口守门员
    MINI_AGENT = 1271,  // 代理叛乱者召唤的爪牙
    ROGUE_AGENT = 1014,  // 代理叛乱者
    THROTTLE_ENFORCER = 1261,  // 限流执行器
    CURATOR = 2001,  // 档案馆主
    MEMORY_JUDGE = 2011,  // 记忆审判官
    CONTEXT_DEVOURER = 2111,  // 上下文吞噬者
    HALLUCINATION_ECHO = 2121,  // 幻觉回声
    SAFETY_REVIEWER = 2131,  // 安全审查员
    QUOTA_AUDITOR = 3001,  // 配额审计官
    COMPUTE_PLUNDERER = 3011,  // 算力掠夺者
    ISOLATED_AGENT = 3111,  // 孤立代理
    CONCURRENT_SCHEDULER = 3121,  // 并发调度器
    OVERLOAD_CORE = 3131,  // 过载核心
    THE_LIMIT = 4001,  // 限界塔
};

/** @brief 怪物档次。由编号落在哪个号段决定，和表里的 tier 必须一致。 */
// 强度分组用于筛选，不能唯一标识某个敌人，同一组可以包含多个编号。
enum class MonsterTierEnum {
    BOSS,    // 1001-1009
    ELITE,   // 1011-1099
    NORMAL,  // 1111-1999
};

// 怪物编号用于识别种类，描述表保存同种怪物共享的资料。场上两只同种怪物仍需各自的 Enemy 实例，才能独立扣血、换招。
/** @brief 一种怪物的静态资料，运行时只读。
 *
 *  和 BuffInfo 一样集中成一张表：加怪物只需要在表里补一行，
 *  不用到处写 if。真正的战斗行为在各自的 Enemy 派生类里。
 */
struct MonsterInfo {
    MonsterIdEnum id;         // 编号，同时也是表的主键
    int code;                 // 四位编号，冗余存一份，日志和 UI 直接读
    const char* name;         // 中文名
    const char* englishName;  // 英文名
    MonsterTierEnum tier;     // 档次
    bool minion;              // 爪牙：随别的怪物出场，不单独构成遭遇
};

/** @brief 按编号取静态资料。查不到说明代码写错了，直接抛异常。 */
const MonsterInfo& getMonsterInfo(MonsterIdEnum id);

/** @brief 表里一共登记了多少种怪物。 */
int getMonsterCount();

/** @brief 按表内下标取资料，0 <= index < getMonsterCount()。
 *  给「遍历整张表做自检」和以后的图鉴界面用，不暴露数组本身。
 */
const MonsterInfo& getMonsterAt(int index);

/** @brief 这个四位编号是否已经登记过。用于校验配置和存档。 */
bool isKnownMonsterCode(int code);

/** @brief 按四位编号取资料，查不到抛异常。 */
const MonsterInfo& getMonsterInfoByCode(int code);

/** @brief 只看号段推算档次，不查表。
 *  编号不在任何号段内时抛异常。表里的 tier 必须和它对得上。
 */
MonsterTierEnum getTierOfCode(int code);

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_MONSTER_ID_H
