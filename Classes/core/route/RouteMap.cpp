#include "core/route/RouteMap.h"

#include <algorithm>
#include <cassert>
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

    floors.resize(STANDARD_FLOORS);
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
    floors[REST_BEFORE_BOSS][BOSS_LANE] = {RoomKind::BOSS, 1 << BOSS_LANE};
    floors.back()[BOSS_LANE] = {RoomKind::REWARD, 0};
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
    combatChance =
        kind == RoomKind::COMBAT ? 10 : std::min(64, combatChance + 10);
    shopChance = kind == RoomKind::SHOP ? 3 : std::min(18, shopChance + 3);
    treasureChance =
        kind == RoomKind::TREASURE ? 2 : std::min(12, treasureChance + 2);
    return kind;
}
