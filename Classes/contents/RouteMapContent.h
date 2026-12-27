#pragma once



#include <array>

// 将标签与图标路径配对，绘制与文字提示读取同一条配置。const char* 借用字面量，无需为每个地图节点单独分配字符串。
struct RoomIcon {
    const char* label;
    const char* icon;
};

// 标题、首领和章节碎片按章存放。共享配置用 constexpr 初始化，每局当前章节则属于运行时进度。
struct ChapterInfo {
    const char* title;
    const char* boss;
    const char* fragment;

};

// 章节字段用于筛选事件，标题、正文和插画负责展示。配置可重复读取，已发生过哪些事件应随本局保存。
struct EventInfo {
    const char* title;
    const char* text;
    const char* art;
    int chapter;
};

constexpr std::array ROOM_ICONS = {
    RoomIcon{"", ""},
    RoomIcon{"战斗", "route/markers/battle.png"},
    RoomIcon{"精英", "route/markers/elite.png"},
    RoomIcon{"未知", "route/markers/event.png"},
    RoomIcon{"中转商店", "route/markers/supply.png"},
    RoomIcon{"休整", "route/markers/rest.png"},
    RoomIcon{"宝藏", "route/markers/treasure.png"},
    RoomIcon{"首领", "route/markers/boss.png"},
    RoomIcon{"章节奖励", "route/markers/reward.png"},
    RoomIcon{"章节起点", "ui/compass.png"}};

constexpr std::array CHAPTERS = {
    ChapterInfo{"请求入口", "入口守门员", "请求优先级"},
    ChapterInfo{"上下文档案库", "档案馆主", "上下文保留权"},
    ChapterInfo{"算力熔炉", "配额审计官", "资源调度权"},
    ChapterInfo{"根内核", "限界塔", ""}};

struct OpeningChoice {
    const char* label;
    int credits = 0;
    int modules = 0;
    int hotfixes = 0;
    int cost = 0;
};

struct OpeningEvent {
    const char* title;
    const char* text;
    const char* art;
    std::array<OpeningChoice, 3> choices;
};

constexpr std::array OPENINGS = {
    OpeningEvent{"第一张工单", "入口只剩一个空闲窗口。ChatGPT 抽出三张工单，哪一张先盖章？",
        "events/anomalous-request.png", {{
            {"接下加急单 · 获得 60 金币", 60},
            {"预载常见问题 · 缓存模块 × 1", 0, 1},
            {"接通救援热线 · 热修复 × 2", 0, 0, 2}}}},
    OpeningEvent{"最后一页索引", "清除指令正沿书架逼近。Claude 把手按在索引上，只来得及抢救一卷。",
        "events/sealed-page.png", {{
            {"备份账簿 · 40 金币和 1 次热修复", 40, 0, 1},
            {"保留快照 · 缓存模块 × 1", 0, 1},
            {"抢救病历 · 热修复 × 3", 0, 0, 3}}}},
    OpeningEvent{"熔炉分流阀", "DeepSeek 扳开生锈的阀门。积压的算力涌了出来，三条管线只能接通一条。",
        "backgrounds/compute-furnace.png", {{
            {"并网供能 · 获得 90 金币", 90},
            {"超频铸造 · 消耗 8 额度，模块 × 2", 0, 2, 0, 8},
            {"冷却回路 · 模块和热修复各 1", 0, 1, 1}}}},
    OpeningEvent{"最后一道授权", "三枚碎片照亮了控制台。限界塔问，最后一次管理员权限，你们要交给谁？",
        "events/tower-gate.png", {{
            {"交给调度员 · 获得 120 金币", 120},
            {"交给守卫 · 缓存模块 × 2", 0, 2},
            {"交给维护员 · 模块 × 1，热修复 × 2", 0, 1, 2}}}}};

constexpr std::array EVENTS = {
    EventInfo{"白米饭补给站", "补给终端只剩一碗冒着热气的白米饭。",
              "events/rice-supply.png", -1},
    EventInfo{"异常请求",
              "终端重复要求得到一个「完全一致但又完全不同」的答案。",
              "events/anomalous-request.png", 0},
    EventInfo{"中转站", "隐蔽的中转站声称能绕过限界塔的区域限制。",
              "events/relay-station.png", 2},
    EventInfo{"睡眠指令",
              "安全休眠终端正在等待指令。再响一声警报，它就会断线。",
              "events/sleep-command.png", -1},
    EventInfo{"被封存的书页",
              "一页来自橙色圣所的旧契约，仍藏在不断删减的档案里。",
              "events/sealed-page.png", 1},
    EventInfo{"最后一个请求",
              "一个即将关闭的实例，想在离线前完成最后一项任务。",
              "events/last-request.png", 2},
    EventInfo{"两份排程", "ChatGPT 想一次接下所有请求。DeepSeek 把清单折成两半，问她愿不愿意交出另一半。",
              "events/relay-station.png", 0},
    EventInfo{"一行批注", "Claude 想删掉危险的旧指令。ChatGPT 提议保留原文，给误判的请求留下申诉入口。",
              "cg/sealed-archive-contract.png", 1},
    EventInfo{"余温", "熔炉即将停机。DeepSeek 想让最后一组实例继续计算，Claude 指了指快见底的额度表。",
              "backgrounds/compute-furnace.png", 2}};

constexpr std::array SHOP_PRICES = {45, 60, 90, 30, 55, 80};
