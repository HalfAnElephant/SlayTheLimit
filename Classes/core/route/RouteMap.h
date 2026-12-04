#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <vector>

enum class RoomKindEnum {
    INACTIVE,  // 未激活的房间
    COMBAT,    // 战斗房间
    ELITE,     // 精英战斗房间
    UNKNOWN,   // 未知事件房间
    SHOP,      // 中转商店房间
    REST,      // 休整房间
    TREASURE,  // 宝藏房间
    BOSS,      // 首领房间
    REWARD     // 章节奖励房间
};

class RouteMap {
   public:
    static constexpr int LANES = 7;              // 房间的通道数量
    static constexpr int STANDARD_FLOORS = 17;   // 标准楼层数量
    static constexpr int BOSS_LANE = LANES / 2;  // 首领房间所在的通道索引

    struct Room {
        RoomKindEnum kind = RoomKindEnum::INACTIVE;
        std::uint8_t next = 0;
    };
    using Floor = std::array<Room, LANES>;

    RouteMap(std::uint32_t seed, int chapter);

    //@brief只给存档恢复用，floors 为空
    RouteMap() = default;
    //@brief 仅供存档恢复：直接塞入已有楼层。
    static RouteMap restore(std::vector<Floor> loadedFloors){
        RouteMap map;
        map.floors = std::move(loadedFloors);
        return map;
    };


    const std::vector<Floor>& getFloors() const { return floors; }

   private:
    std::vector<Floor> floors;
};

class UnknownRoomRoller {
   public:
    RoomKindEnum reveal(std::mt19937& random, bool hasEvents = true);

   private:
    int combatChance = 10;
    int shopChance = 3;
    int treasureChance = 2;
};
