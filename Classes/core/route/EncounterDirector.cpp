// Classes/core/route/EncounterDirector.cpp
#include "core/route/EncounterDirector.h"

#include <algorithm>
#include <array>
#include <stdexcept>

EncounterBag::EncounterBag(std::span<const EncounterIdEnum> pool,
                           std::mt19937& random)
    : pool(pool), remaining(pool.begin(), pool.end()), random(&random) {
    if (this->pool.empty()) {
        throw std::invalid_argument("encounter bag requires a non-empty pool");
    }
    std::shuffle(remaining.begin(), remaining.end(), *this->random);
}

EncounterIdEnum EncounterBag::draw() {
    if (remaining.empty()) {
        refill();
    }
    lastDrawn = remaining.back();
    hasDrawn = true;
    remaining.pop_back();
    return lastDrawn;
}

void EncounterBag::refill() {
    remaining.assign(pool.begin(), pool.end());
    std::shuffle(remaining.begin(), remaining.end(), *random);

    // 池子刚重置时，避免和上一只撞车。
    // draw() 取的是 back()，所以只要把撞上的那只挪到别处就够了。
    // 池子只有 1 个的时候没法错开，直接放弃——精英池现在就只有一个。
    if (hasDrawn && remaining.size() > 1 && remaining.back() == lastDrawn) {
        std::swap(remaining.back(), remaining.front());
    }
}

EncounterDirector::EncounterDirector(std::uint32_t seed)
    : random(seed),
      weakBag(getWeakPool(), random),
      strongBag(getStrongPool(), random),
      eliteBag(getElitePool(), random) {
    // 这里不抽 Boss：Boss 由 startChapter() 统一负责，
    // 这样第一章和后面几章走的是同一条代码路径，
    // 不会因为构造函数多抽一次而让第一章的 Boss 跟别的章不同步。
    // 种子只在这一次构造时用掉，之后整局都靠引擎状态往前推。
}

namespace {
using Id = EncounterIdEnum;
constexpr Id GATE_STRONG[] = {Id::THROTTLE_ENFORCER, Id::INKLETS,
    Id::STRANGLER_AND_FRIEND, Id::PAIR_OF_NIBBITS, Id::MAWLER,
    Id::SHROOM_AND_SLIME, Id::HALLUCINATION_FOGCAP};
constexpr Id GATE_ELITES[] = {Id::ROGUE_AGENT, Id::BYRDONIS, Id::PARASITE_PROCESS};
constexpr Id ARCHIVE[] = {Id::CONTEXT_DEVOURER, Id::HALLUCINATION_ECHO, Id::SAFETY_REVIEWER};
constexpr Id ARCHIVE_STRONG[] = {Id::CONTEXT_DEVOURER, Id::HALLUCINATION_ECHO,
    Id::SAFETY_REVIEWER, Id::RUBY_RAIDERS, Id::OVERGROWTH_CRAWLERS, Id::VINE_SHAMBLER};
constexpr Id ARCHIVE_ELITES[] = {Id::MEMORY_JUDGE, Id::LEGACY_COLOSSUS};
constexpr Id FURNACE[] = {Id::ISOLATED_AGENT, Id::CONCURRENT_SCHEDULER, Id::OVERLOAD_CORE};
constexpr Id FURNACE_STRONG[] = {Id::ISOLATED_AGENT, Id::CONCURRENT_SCHEDULER,
    Id::OVERLOAD_CORE, Id::CUBEX_CONSTRUCT, Id::OVERGROWTH_FLORA, Id::SWARM_OF_SLIMES};
constexpr Id FURNACE_ELITES[] = {Id::COMPUTE_PLUNDERER};
// 把同一章使用的候选集合放在一起，选章时整体切换。该类型只服务于实现，调用方只需提供章节和种子。
struct ChapterPool {
    std::span<const Id> weak;
    std::span<const Id> strong;
    std::span<const Id> elite;
    Id boss;
};
const std::array<ChapterPool, 4> CHAPTER_POOLS{{
    {getWeakPool(), GATE_STRONG, GATE_ELITES, Id::GATEKEEPER},
    {ARCHIVE, ARCHIVE_STRONG, ARCHIVE_ELITES, Id::CURATOR},
    {FURNACE, FURNACE_STRONG, FURNACE_ELITES, Id::QUOTA_AUDITOR},
    {FURNACE, FURNACE_STRONG, getBossPool(), Id::THE_LIMIT},
}};
}  // namespace

EncounterDirector::EncounterDirector(std::uint32_t seed, int chapter)
    : random(seed ^ (0x85ebca6bu * (chapter + 1u))),
      weakBag(CHAPTER_POOLS.at(chapter).weak, random),
      strongBag(CHAPTER_POOLS.at(chapter).strong, random),
      eliteBag(CHAPTER_POOLS.at(chapter).elite, random),
      bossEncounter(CHAPTER_POOLS.at(chapter).boss) {}

void EncounterDirector::startChapter() {
    // 每章重新数「前 3 场」。
    weakCombatsLeft = 3;

    // Boss 在章节开始时定下来，整章不变：
    // 否则同一章两次进 Boss 房会抽到不同的 Boss，存档也没法复现。
    const std::span<const EncounterIdEnum> pool = getBossPool();
    std::uniform_int_distribution<int> dist(0,
                                            static_cast<int>(pool.size()) - 1);
    bossEncounter = pool[dist(random)];
}

EncounterIdEnum EncounterDirector::nextCombat() {
    // 前 3 场：弱怪池。抽满 3 次之后就不再碰它了。
    if (weakCombatsLeft > 0) {
        --weakCombatsLeft;
        return weakBag.draw();
    }
    // 之后：强怪池，抽完自动重置。
    return strongBag.draw();
}

EncounterIdEnum EncounterDirector::nextElite() {
    return eliteBag.draw();
}
