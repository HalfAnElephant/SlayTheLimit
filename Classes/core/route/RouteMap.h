#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <vector>

// 地图格子的类型与通道下标分开，无效格也有明确标记，避免误当作可进入的未知房。
enum class RoomKindEnum {
    INACTIVE,  // 未激活的房间
    COMBAT,    // 战斗房间
    ELITE,     // 精英战斗房间
    UNKNOWN,   // 未知事件房间
    SHOP,      // 中转商店房间
    REST,      // 休整房间
    TREASURE,  // 宝藏房间
    BOSS,      // 首领房间
    REWARD,    // 章节奖励房间
    START      // 章节起点
};

// 地图把楼层与通道映射到固定大小的数组。常量属于整种地图，static constexpr 使它们能参与数组长度计算，实例只保存自己的布局。
// 路线生成与场景绘制分开，测试可以直接检查可达性，不必初始化窗口或模拟点击。
class RouteMap {
   public:
    static constexpr int LANES = 7;              // 房间的通道数量
    static constexpr int STANDARD_FLOORS = 18;   // 标准楼层数量
    static constexpr int BOSS_LANE = LANES / 2;  // 首领房间所在的通道索引

    // 地图中的房间以种类和下一层连接位表示。一个字节可容纳七条通道的标记，允许一个房间有多个出口。
    // 嵌套命名表明 Room 的含义依赖地图坐标，与网络房间互不相关。
    struct Room {
        RoomKindEnum kind = RoomKindEnum::INACTIVE;
        std::uint8_t next = 0;
    };
    using Floor = std::array<Room, LANES>;

    RouteMap(std::uint32_t seed, int chapter);

    // 用位置编号记录行程，分岔间可能经过不同数量的节点。
    static int node(int row, int lane) { return row * LANES + lane; }
    const Room& room(int id) const { return floors.at(id / LANES).at(id % LANES); }
    std::vector<int> destinations(int from) const;
    bool connects(int from, int to) const;

    const std::vector<Floor>& getFloors() const { return floors; }

   private:
    void generateRoutes(std::uint32_t seed, int chapter);
    std::vector<Floor> floors;
};

// 未知房间的概率依赖先前结果。把概率留在实例内，多个旅程可分别维护自己的历史。
// record 用于记录结果，reveal 还会推进外部随机引擎。若预览时重复抽取，会影响之后的随机序列。
class UnknownRoomRoller {
   public:
    void record(RoomKindEnum kind);
    RoomKindEnum reveal(std::mt19937& random, bool hasEvents = true);

   private:
    int combatChance = 10;
    int shopChance = 3;
    int treasureChance = 2;
};
