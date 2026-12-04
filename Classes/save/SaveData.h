#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/cards/Card.h"
#include "core/route/RouteMap.h"

enum class SavePositionEnum{
    MAP,
    REWARD
};

struct SaveData {
    SavePositionEnum position = SavePositionEnum::MAP;
    //seed
    std::uint32_t seed = 0;// 地图种子，用于同种子重开
    std::string randomState;//完整状态，用于精确恢复随机序列
    //局内数据
    int chapter = 0;
    int maxHealth = 0;
    int health = 0;
    int credits = 0;
    std::vector<CardIdEnum> deck;
    std::vector<int> route;
    std::vector<int> seenEvents;
    //地图
    std::vector<int> roomKinds;//每层每通道的房间类型
    std::vector<int> roomNext;//每层每通道的下一房间
    std::vector<int> revealedRooms;//已揭示的未知房型
    //已进入待完成房间
    int pendingFloor = -1;// 第几层，-1 = 没有
    int pendingLane  = -1;   // 第几个通道，-1 = 没有
    bool isFinished = false; // 是否已完成游戏
    bool isLost = false;

    std::string serialize() const;//序列化
    static bool deserialize(const std::string& text, SaveData& out);//反序列化


};