#include "core/route/RouteMap.h"
// 读路线时要区分房间存在与两个房间相连。前者看房间种类，后者还需检查上一层的出口位，不能仅凭相邻列判断可走。

#include <algorithm>
#include <cassert>
#include <bit>
#include <numeric>

namespace {

using RoomKind = RoomKindEnum;

constexpr int FIRST_ELITE_FLOOR = 6;  // 第一个精英房间所在的楼层
constexpr int REST_BEFORE_BOSS = 15;  // 首领房间前的休整房间所在的楼层
constexpr int TREASURE_FLOOR = 9;     // 宝藏房间所在的楼层
constexpr int PATH_COUNT = 6;         // 路径的数量

/**
 * @brief 检查给定楼层的路径是否交叉。
 * @param floor 当前楼层的房间数组。
 * @param from 起始位置。
 * @param to 目标位置。
 * @return 如果路径交叉，返回 true；否则返回 false。
 */
bool crosses(const RouteMap::Floor& floor, int from, int to) {
    for (int other = 0; other < RouteMap::LANES; ++other) {
        for (int target = 0; target < RouteMap::LANES; ++target) {
            if ((floor[other].next & (1 << target)) &&
                (from - other) * (to - target) < 0) {
                return true;
            }
        }
    }
    return false;
}

/**
 * @brief 根据给定的楼层和通道，随机生成一个房间类型。
 * @param floors 当前的楼层数组。
 * @param row 当前楼层的索引。
 * @param lane 当前通道的索引。
 * @param random 随机数生成器。
 * @return 返回生成的房间类型。
 */
RoomKind rollRoom(const std::vector<RouteMap::Floor>& floors,
                  int row,
                  int lane,
                  std::mt19937& random) {
    constexpr std::array kinds = {RoomKind::COMBAT, RoomKind::UNKNOWN,
                                  RoomKind::ELITE, RoomKind::SHOP,
                                  RoomKind::REST};
    constexpr std::array weights = {53, 22, 8, 5, 12};
    std::array<int, kinds.size()> allowed = weights;
    const int floor = row + 1;
    if (floor < FIRST_ELITE_FLOOR) {
        allowed[2] = 0;
        allowed[4] = 0;
    }
    if (floor == REST_BEFORE_BOSS - 1) {
        allowed[4] = 0;
    }
    for (const auto& parent : floors[row - 1]) {
        if (!(parent.next & (1 << lane))) {
            continue;
        }
        for (std::size_t index = 0; index < kinds.size(); ++index) {
            // 未知房和战斗均可组成邻接选项，稀有房型避免沿同一条路连续出现。
            if (index >= 2 && parent.kind == kinds[index]) {
                allowed[index] = 0;
            }
            if (index < 2) {
                continue;
            }
            for (int sibling = 0; sibling < lane; ++sibling) {
                if ((parent.next & (1 << sibling)) &&
                    floors[row][sibling].kind == kinds[index]) {
                    allowed[index] = 0;
                }
            }
        }
    }
    const int total = std::accumulate(allowed.begin(), allowed.end(), 0);
    int roll = std::uniform_int_distribution<>(0, total - 1)(random);
    for (std::size_t index = 0; index < kinds.size(); ++index) {
        roll -= allowed[index];
        if (roll < 0) {
            return kinds[index];
        }
    }
    assert(false);
    return RoomKind::COMBAT;
}

}  // namespace

/**
 * @brief 构造函数，根据给定的随机种子和章节号生成路线图。
 * @param seed 随机种子，用于生成随机路线。
 * @param chapter 章节号，用于确定路线图的结构。
 */
RouteMap::RouteMap(std::uint32_t seed, int chapter) {
    generateRoutes(seed, chapter);
    Floor start{};
    auto& entrance = start[BOSS_LANE];
    entrance.kind = RoomKind::START;
    for (int lane = 0; lane < LANES; ++lane)
        if (floors.front()[lane].kind != RoomKind::INACTIVE) entrance.next |= 1 << lane;
    floors.insert(floors.begin(), start);
}

// 先按原楼层编号生成路线，保持旧存档的种子布局。
void RouteMap::generateRoutes(std::uint32_t seed, int chapter) {
    if (chapter == 3) {
        floors.resize(4);
        constexpr std::array rooms = {RoomKind::REST, RoomKind::SHOP,
                                      RoomKind::ELITE, RoomKind::BOSS};
        for (std::size_t row = 0; row < rooms.size(); ++row) {
            floors[row][BOSS_LANE] = {
                rooms[row], static_cast<std::uint8_t>(
                                row + 1 < rooms.size() ? 1 << BOSS_LANE : 0)};
        }
        return;
    }

    floors.resize(STANDARD_FLOORS - 1);
    std::mt19937 random(
        seed ^ (0x9e3779b9u * (static_cast<std::uint32_t>(chapter) + 1)));
    std::array<int, LANES> starts{};
    std::iota(starts.begin(), starts.end(), 0);
    std::shuffle(starts.begin(), starts.end(), random);
    for (int path = 0; path < PATH_COUNT; ++path) {
        int lane = path < 2
                       ? starts[path]
                       : std::uniform_int_distribution<>(0, LANES - 1)(random);
        for (int row = 0; row < REST_BEFORE_BOSS - 1; ++row) {
            auto& floor = floors[row];
            std::array<int, 3> options{};
            int count = 0;
            for (int to = std::max(0, lane - 1);
                 to <= std::min(LANES - 1, lane + 1); ++to) {
                if (!crosses(floor, lane, to)) {
                    options[count++] = to;
                }
            }
            assert(count > 0);
            const int to =
                options[std::uniform_int_distribution<>(0, count - 1)(random)];
            floor[lane].kind = RoomKind::COMBAT;
            floor[lane].next |= 1 << to;
            lane = to;
        }
        floors[REST_BEFORE_BOSS - 1][lane] = {RoomKind::REST, 1 << BOSS_LANE};
    }
    for (int row = 1; row < REST_BEFORE_BOSS - 1; ++row) {
        for (int lane = 0; lane < LANES; ++lane) {
            auto& room = floors[row][lane];
            if (room.kind != RoomKind::INACTIVE) {
                room.kind = row + 1 == TREASURE_FLOOR
                                ? RoomKind::TREASURE
                                : rollRoom(floors, row, lane, random);
            }
        }
    }
    // 只在整张地图缺少该房型时替换一个普通节点，保留原有连线。
    const auto ensureRoom = [&](RoomKind kind, int first, int last) {
        std::vector<Room*> candidates;
        for (int row = 0; row < STANDARD_FLOORS - 1; ++row) {
            for (auto& room : floors[row]) {
                if (room.kind == kind) return;
                if (row >= first && row <= last &&
                    (room.kind == RoomKind::COMBAT || room.kind == RoomKind::UNKNOWN)) {
                    candidates.push_back(&room);
                }
            }
        }
        if (!candidates.empty()) {
            const auto index = std::uniform_int_distribution<std::size_t>(
                0, candidates.size() - 1)(random);
            candidates[index]->kind = kind;
        }
    };
    ensureRoom(RoomKind::SHOP, 1, 4);
    ensureRoom(RoomKind::ELITE, 5, 13);
    // 把支路上的部分普通房间收为路径转折点。保留连线，不跳过分叉和补给。
    for (int row : {2, 4, 6, 10, 12}) {
        std::vector<int> candidates;
        int active = 0;
        for (int lane = 0; lane < LANES; ++lane) {
            auto& room = floors[row][lane];
            if (room.kind != RoomKind::INACTIVE) ++active;
            if ((room.kind == RoomKind::COMBAT || room.kind == RoomKind::UNKNOWN) &&
                std::has_single_bit(room.next)) candidates.push_back(lane);
        }
        if (active < 2 || candidates.empty()) continue;
        std::shuffle(candidates.begin(), candidates.end(), random);
        for (int i = 0; i < std::min(active / 2, static_cast<int>(candidates.size())); ++i)
            floors[row][candidates[i]].kind = RoomKind::INACTIVE;
    }
    floors[REST_BEFORE_BOSS][BOSS_LANE] = {RoomKind::BOSS, 1 << BOSS_LANE};
    floors.back()[BOSS_LANE] = {RoomKind::REWARD, 0};
}

std::vector<int> RouteMap::destinations(int from) const {
    std::vector<int> result;
    const int row = from < 0 ? 0 : from / LANES + 1;
    if (row >= static_cast<int>(floors.size())) return result;
    for (int lane = 0; lane < LANES; ++lane) {
        if (from >= 0 && !(room(from).next & (1 << lane))) continue;
        int id = node(row, lane);
        const auto& target = room(id);
        if (target.kind == RoomKind::INACTIVE) {
            if (!target.next) continue;
            id = node(row + 1, std::countr_zero(target.next));
        }
        if (std::find(result.begin(), result.end(), id) == result.end())
            result.push_back(id);
    }
    return result;
}

bool RouteMap::connects(int from, int to) const {
    const auto next = destinations(from);
    return std::find(next.begin(), next.end(), to) != next.end();
}

RoomKindEnum UnknownRoomRoller::reveal(std::mt19937& random, bool hasEvents) {
    const int outcomeCount =
        hasEvents ? 100 : combatChance + shopChance + treasureChance;
    const int roll =
        std::uniform_int_distribution<>(0, outcomeCount - 1)(random);
    const auto kind = roll < combatChance                ? RoomKind::COMBAT
                      : roll < combatChance + shopChance ? RoomKind::SHOP
                      : roll < combatChance + shopChance + treasureChance
                          ? RoomKind::TREASURE
                          : RoomKind::UNKNOWN;
    record(kind);
    return kind;
}

void UnknownRoomRoller::record(RoomKind kind) {
    combatChance =
        kind == RoomKind::COMBAT ? 10 : std::min(64, combatChance + 10);
    shopChance = kind == RoomKind::SHOP ? 3 : std::min(18, shopChance + 3);
    treasureChance =
        kind == RoomKind::TREASURE ? 2 : std::min(12, treasureChance + 2);
}
