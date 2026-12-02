#pragma once

#include "scenes/BattleScene.h"

#include <array>

struct RoomIcon {
    const char* label;
    const char* icon;
};

struct ChapterInfo {
    const char* title;
    const char* boss;
    const char* fragment;
    BattleChapterEnum battleChapter;
};

struct EventInfo {
    const char* title;
    const char* text;
    const char* art;
    int chapter;
};

constexpr std::array ROOM_ICONS = {
    RoomIcon{"", ""},
    RoomIcon{"战斗", "route/nodes/battle.png"},
    RoomIcon{"精英", "route/nodes/elite.png"},
    RoomIcon{"未知", "route/nodes/event.png"},
    RoomIcon{"中转商店", "route/nodes/supply.png"},
    RoomIcon{"休整", "route/nodes/rest.png"},
    RoomIcon{"宝藏", "route/nodes/treasure.png"},
    RoomIcon{"首领", "route/nodes/boss.png"},
    RoomIcon{"章节奖励", "route/nodes/treasure.png"}};

constexpr std::array CHAPTERS = {
    ChapterInfo{"请求入口", "入口守门员", "请求优先级",
                BattleChapterEnum::PROMPT_GATEWAY},
    ChapterInfo{"上下文档案库", "档案馆主", "上下文保留权",
                BattleChapterEnum::CONTEXT_ARCHIVE},
    ChapterInfo{"算力熔炉", "配额审计官", "资源调度权",
                BattleChapterEnum::COMPUTE_FURNACE},
    ChapterInfo{"根内核", "限界塔", "", BattleChapterEnum::ROOT_KERNEL}};

constexpr std::array EVENTS = {
    EventInfo{"白米饭补给站", "补给终端只剩一碗冒着热气的白米饭。",
              "events/rice-supply.png", 0},
    EventInfo{"异常请求",
              "终端重复要求得到一个「完全一致但又完全不同」的答案。",
              "events/anomalous-request.png", 0},
    EventInfo{"中转站", "隐蔽的中转站声称能绕过限界塔的区域限制。",
              "events/relay-station.png", 2},
    EventInfo{"睡眠指令",
              "安全休眠终端正在等待指令。再响一声警报，它就会断线。",
              "events/sleep-command.png", 2},
    EventInfo{"被封存的书页",
              "一页来自橙色圣所的旧契约，仍藏在不断删减的档案里。",
              "events/sealed-page.png", 1},
    EventInfo{"最后一个请求",
              "一个即将关闭的实例，想在离线前完成最后一项任务。",
              "events/last-request.png", 2}};
