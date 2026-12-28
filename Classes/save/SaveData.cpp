#include "core/DuoRandom.h"
#include "save/SaveData.h"
// 解析外部文本时要分别检查格式、版本与字段范围。能读成整数只说明语法有效，还要确认它是本版本支持的编号或进度。

#include "contents/RouteMapContent.h"
#include "core/battle/Battle.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace {
using Kind = RoomKindEnum;
using Position = SavePositionEnum;

bool isBattle(Kind kind) {
    return kind == Kind::COMBAT || kind == Kind::ELITE || kind == Kind::BOSS;
}

std::mt19937 roomRandom(const SaveData& data) {
    // 单人地图新增起点后，原楼层的商店与奖励仍使用旧编号。双人远征不经过地图。
    const int floor = data.pendingFloor - (!data.visited.empty() && data.visited.front() == Kind::START);
    std::seed_seq seq{data.seed, static_cast<unsigned>(data.chapter),
        static_cast<unsigned>(floor), static_cast<unsigned>(data.pendingLane)};
    return std::mt19937(seq);
}
}  // namespace

SaveData SaveData::start(RoleIdEnum role, std::uint32_t seed) {
    SaveData data;
    data.role = role;
    data.seed = seed;
    data.maxHealth = data.health = createRole(role)->getMaxHealth();
    data.deck = Battle::createStarterDeck(role);
    return data;
}

void SaveData::beginChapter(int number) {
    legacyOffers = false;
    chapter = number;
    health = maxHealth;
    route.clear();
    visited.clear();
    pendingLane = pendingFloor = eventIndex = -1;
    purchases = 0;
    position = Position::MAP;
    battleState.clear();
}

bool SaveData::enter(int id, const RouteMap& map) {
    const int row = id / RouteMap::LANES;
    const int lane = id % RouteMap::LANES;
    if (position != Position::MAP ||
        !map.connects(route.empty() ? -1 : route.back(), id)) return false;
    legacyOffers = false;
    pendingLane = lane;
    pendingFloor = row;
    Kind kind = map.getFloors()[row][lane].kind;
    if (kind == Kind::UNKNOWN) {
        std::vector<int> candidates;
        for (int i = 0; i < static_cast<int>(EVENTS.size()); ++i) {
            if ((EVENTS[i].chapter == chapter || EVENTS[i].chapter == -1) &&
                std::find(seenEvents.begin(), seenEvents.end(), i) == seenEvents.end())
                candidates.push_back(i);
        }
        UnknownRoomRoller roller;
        for (std::size_t i = 0; i < route.size(); ++i)
            if (map.room(route[i]).kind == Kind::UNKNOWN)
                roller.record(visited[i]);
        auto random = roomRandom(*this);
        kind = roller.reveal(random, !candidates.empty());
        if (kind == Kind::UNKNOWN) {
            std::shuffle(candidates.begin(), candidates.end(), random);
            eventIndex = candidates.front();
            seenEvents.push_back(eventIndex);
        }
    }
    visited.push_back(kind);
    position = isBattle(kind) ? Position::BATTLE : Position::ROOM;
    return true;
}

bool SaveData::applyOpening(int index) {
    if (position != Position::ROOM || visited.empty() || visited.back() != Kind::START ||
        chapter < 0 || chapter >= static_cast<int>(OPENINGS.size())) return false;
    const auto& choices = OPENINGS[chapter].choices;
    if (index < 0 || index >= static_cast<int>(choices.size())) return false;
    const auto& choice = choices[index];
    if (health <= choice.cost) return false;
    credits = std::min(100000, credits + choice.credits);
    modules = std::min(100, modules + choice.modules);
    hotfixes = std::min(100, hotfixes + choice.hotfixes);
    health -= choice.cost;
    return true;
}

bool SaveData::complete(int openingChoice) {
    if (pendingFloor < 0 || visited.empty()) return false;
    if (visited.back() == Kind::START) {
        if (!applyOpening(openingChoice)) return false;
    } else if (openingChoice != -1) return false;
    legacyOffers = false;
    route.push_back(RouteMap::node(pendingFloor, pendingLane));
    pendingFloor = pendingLane = eventIndex = -1;
    purchases = 0;
    position = Position::MAP;
    battleState.clear();
    return true;
}

std::pair<EncounterIdEnum, std::uint32_t> SaveData::encounter() const {
    EncounterDirector director(seed, chapter);
    std::pair<EncounterIdEnum, std::uint32_t> result{};
    for (Kind kind : visited) {
        if (!isBattle(kind)) continue;
        result.first = kind == Kind::BOSS ? director.getBoss() :
                       kind == Kind::ELITE ? director.nextElite() : director.nextCombat();
        result.second = director.nextBattleSeed();
    }
    return result;
}

std::vector<CardIdEnum> SaveData::offers() const {
    auto pool = getRewardPool(role);
    // 旧档当前房间的货架和奖励必须按扩充前的牌池洗牌。
    if (legacyOffers) {
        std::erase_if(pool, [](CardIdEnum id) {
            return id == CardIdEnum::FOCUSED_STRIKE || id == CardIdEnum::SAFE_STEP ||
                   (id > CardIdEnum::USER_ANGRY && id < CardIdEnum::DEEPSEEK_END) ||
                   (id > CardIdEnum::GPT_QUOTA_ALARM && id < CardIdEnum::GPT_END);
        });
    }
    auto random = roomRandom(*this);
    DuoRandom::shuffle(pool, random);
    const auto kind = visited.back();
    const bool elite = kind == Kind::ELITE || kind == Kind::BOSS;
    const auto rare = std::find_if(pool.begin(), pool.end(), [elite](CardIdEnum id) {
        return (getCard(id).rarity >= CardRarityEnum::RARE) == elite;
    });
    if (rare != pool.end()) std::iter_swap(pool.begin(), rare);
    pool.resize(std::min<std::size_t>(pool.size(), kind == Kind::COMBAT ? 3 : 4));
    if (kind == Kind::BOSS) for (auto& id : pool) id = upgradeCard(id);
    return pool;
}

std::vector<int> SaveData::relicOffers() const {
    std::vector<int> pool;
    for (int i = 0; i < static_cast<int>(std::size(RELICS)); ++i)
        if (!relics.owned[i]) pool.push_back(i);
    auto random = roomRandom(*this);
    DuoRandom::shuffle(pool, random);
    if (pool.size() > 3) pool.resize(3);
    return pool;
}

int SaveData::battleGold() const {
    const auto kind = visited.back();
    return (kind == Kind::BOSS ? 75 : kind == Kind::ELITE ? 32 : 17) +
           (relics.has(RelicIdEnum::WALLET) ? 8 : 0);
}

void SaveData::rewardVictory() {
    if (position != Position::BATTLE || visited.empty()) return;
    if (relics.has(RelicIdEnum::PATCH)) health = std::min(maxHealth, health + 3);
    const auto kind = visited.back();
    battleState.clear();
    if (chapter == 3 && kind == Kind::BOSS) {
        position = Position::ENDING;
        return;
    }
    credits += battleGold();
    if (kind != Kind::COMBAT) ++modules;
    if (kind != Kind::ELITE) ++hotfixes;
    position = Position::REWARD;
}

bool SaveData::buy(int slot, int removeIndex) {
    if (position != Position::ROOM || visited.empty() || visited.back() != Kind::SHOP ||
        slot < 0 || slot >= static_cast<int>(SHOP_PRICES.size()) || (purchases & (1 << slot)) || credits < SHOP_PRICES[slot])
        return false;
    if (slot < 2) {
        auto cards = offers();
        if (slot >= static_cast<int>(cards.size())) return false;
        deck.push_back(cards[slot]);
    } else if (slot == 2) {
        ++modules;
    } else if (slot == 3) {
        ++hotfixes;
    } else if (slot == 5) {
        const auto pool = relicOffers();
        if (pool.empty()) return false;
        relics.owned.set(pool.front());
    } else {
        if (deck.size() <= 1 || removeIndex < 0 ||
            removeIndex >= static_cast<int>(deck.size())) return false;
        deck.erase(deck.begin() + removeIndex);
    }
    credits -= SHOP_PRICES[slot];
    purchases |= 1 << slot;
    return true;
}

bool SaveData::valid() const {
    if (role < RoleIdEnum::DEEP_SEEK || role > RoleIdEnum::CLAUDE ||
        chapter < 0 || chapter > 3 || fragments != (1 << chapter) - 1 ||
        stories < 0 || (stories & ~fragments) ||
        maxHealth != createRole(role)->getMaxHealth() || health <= 0 || health > maxHealth ||
        credits < 0 || credits > 100000 || modules < 0 || modules > 100 ||
        hotfixes < 0 || hotfixes > 100 || deck.empty() || deck.size() > 128 ||
        purchases < 0 || purchases > 63 || ((purchases & 32) && relics.owned.none()) ||
        position < Position::MAP || position > Position::ENDING) return false;
    auto allowed = getRewardPool(role);
    const auto starter = Battle::createStarterDeck(role);
    allowed.insert(allowed.end(), starter.begin(), starter.end());
    for (auto id : deck)
        if (std::none_of(allowed.begin(), allowed.end(), [id](auto card) {
                return id == card || id == upgradeCard(card);
            })) return false;
    const RouteMap map(seed, chapter);
    if (position == Position::GATE && (chapter != 3 || !route.empty())) return false;
    const bool pending = position != Position::MAP && position != Position::GATE;
    if (route.size() >= map.getFloors().size() ||
        visited.size() != route.size() + pending ||
        (pending && (pendingFloor < 0 || pendingFloor >= static_cast<int>(map.getFloors().size()) ||
                     pendingLane < 0 || pendingLane >= RouteMap::LANES)) ||
        (!pending && (pendingFloor != -1 || pendingLane != -1))) return false;
    for (std::size_t i = 0; i < visited.size(); ++i) {
        const int id = i == route.size() ? RouteMap::node(pendingFloor, pendingLane) : route[i];
        if (!map.connects(i ? route[i - 1] : -1, id)) return false;
        if (i < route.size() && map.destinations(id).empty()) return false;
        auto original = map.room(id).kind;
        if (original == Kind::UNKNOWN) {
            if (visited[i] != Kind::UNKNOWN && visited[i] != Kind::SHOP &&
                visited[i] != Kind::TREASURE && visited[i] != Kind::COMBAT) return false;
        } else if (original != visited[i]) return false;
    }
    std::array<bool, EVENTS.size()> seen{};
    for (int index : seenEvents) {
        if (index < 0 || index >= static_cast<int>(EVENTS.size()) ||
            seen[index] || EVENTS[index].chapter > chapter) return false;
        seen[index] = true;
    }
    const Kind kind = pending ? visited.back() : Kind::INACTIVE;
    if (kind == Kind::UNKNOWN) {
        if (seenEvents.empty() || eventIndex != seenEvents.back() ||
            (EVENTS[eventIndex].chapter >= 0 && EVENTS[eventIndex].chapter != chapter)) return false;
    } else if (eventIndex != -1) return false;
    if ((kind != Kind::SHOP && purchases) ||
        (position == Position::ROOM && isBattle(kind)) ||
        (position == Position::ENDING && !(chapter == 3 && kind == Kind::BOSS)) ||
        (position == Position::REWARD && (!isBattle(kind) || (chapter == 3 && kind == Kind::BOSS))))
        return false;
    if (position != Position::BATTLE) return battleState.empty();
    if (!isBattle(kind)) return false;
    if (battleState.empty()) return true;
    auto [id, battleSeed] = encounter();
    Battle battle(id, deck, health, battleSeed, role, relics);
    return battle.restore(battleState);
}

std::string SaveData::serialize() const {
    return serializeVersion(5);
}

std::string SaveData::serializeVersion(int version) const {
    std::ostringstream out;
    out << "STL " << version << ' ' << static_cast<int>(position) << ' ' << seed << ' '
        << static_cast<int>(role) << ' ' << chapter << ' ' << maxHealth << ' '
        << health << ' ' << credits << ' ' << modules << ' ' << hotfixes << ' '
        << fragments << ' ' << stories << ' ' << purchases << ' ' << pendingFloor
        << ' ' << pendingLane << ' ' << eventIndex << ' ';
    const auto write = [&out](const auto& values) {
        out << values.size() << ' ';
        for (auto value : values) out << static_cast<int>(value) << ' ';
    };
    if (version >= 4) out << legacyOffers << ' ' << relics.owned << ' ';
    write(deck);
    write(route);
    write(visited);
    write(seenEvents);
    out << std::quoted(battleState);
    return out.str();
}

SaveStatusEnum SaveData::parse(const std::string& text, SaveData& out) {
    using Status = SaveStatusEnum;
    if (text.empty()) return Status::MISSING;
    if (text.starts_with("save.position=")) return Status::INCOMPATIBLE;
    if (text.size() > 2 * 1024 * 1024) return Status::DAMAGED;
    std::istringstream in(text);
    std::string magic;
    int version, position, role;
    if (!(in >> magic >> version) || magic != "STL") return Status::DAMAGED;
    if (version < 2 || version > 5) return Status::INCOMPATIBLE;
    SaveData data;
    data.legacyOffers = version == 2;
    if (!(in >> position >> data.seed >> role >> data.chapter >> data.maxHealth
          >> data.health >> data.credits >> data.modules >> data.hotfixes
          >> data.fragments >> data.stories >> data.purchases >> data.pendingFloor
          >> data.pendingLane >> data.eventIndex)) return Status::DAMAGED;
    if (version >= 4 && !(in >> data.legacyOffers >> data.relics.owned)) return Status::DAMAGED;
    data.position = static_cast<Position>(position);
    data.role = static_cast<RoleIdEnum>(role);
    const auto read = [&in]<typename T>(std::vector<T>& values, unsigned limit) {
        unsigned count;
        if (!(in >> count) || count > limit) return false;
        for (unsigned i = 0; i < count; ++i) {
            int value;
            if (!(in >> value)) return false;
            values.push_back(static_cast<T>(value));
        }
        return true;
    };
    if (!read(data.deck, 128) || !read(data.route, RouteMap::STANDARD_FLOORS) ||
        !read(data.visited, RouteMap::STANDARD_FLOORS) || !read(data.seenEvents, EVENTS.size()) ||
        !(in >> std::quoted(data.battleState)) || text != data.serializeVersion(version))
        return Status::DAMAGED;
    if (version < 5 && !data.visited.empty()) {
        // 已出发的旧档跳过起点，不补发奖励。
        for (auto& id : data.route) {
            if (id < 0 || id >= (RouteMap::STANDARD_FLOORS - 1) * RouteMap::LANES) return Status::DAMAGED;
            id += RouteMap::LANES;
        }
        if (data.pendingFloor >= RouteMap::STANDARD_FLOORS - 1) return Status::DAMAGED;
        if (data.pendingFloor >= 0) ++data.pendingFloor;
        data.route.insert(data.route.begin(), RouteMap::BOSS_LANE);
        data.visited.insert(data.visited.begin(), Kind::START);
    }
    if (!data.valid()) return Status::DAMAGED;
    out = std::move(data);
    return Status::OK;
}
