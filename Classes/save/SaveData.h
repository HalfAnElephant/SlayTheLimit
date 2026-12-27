#pragma once

#include "core/Relic.h"

#include "core/cards/Card.h"
#include "core/roles/BaseRole.h"
#include "core/route/EncounterDirector.h"
#include "core/route/RouteMap.h"

enum class SavePositionEnum { MAP, ROOM, BATTLE, REWARD, GATE, ENDING };
enum class SaveStatusEnum { OK, MISSING, INCOMPATIBLE, DAMAGED, UNAVAILABLE };

// 主线存档。地图由种子重建，只记下已走的通道和实际揭示的房型。
struct SaveData {
    SavePositionEnum position = SavePositionEnum::MAP;
    std::uint32_t seed = 0;
    RoleIdEnum role = RoleIdEnum::DEEP_SEEK;
    int chapter = 0;
    int maxHealth = 0;
    int health = 0;
    int credits = 99;
    RelicBag relics;
    int modules = 0;
    int hotfixes = 0;
    int fragments = 0;
    int stories = 0;
    int purchases = 0;
    int pendingFloor = -1;
    int pendingLane = -1;
    int eventIndex = -1;
    std::vector<CardIdEnum> deck;
    std::vector<int> route;
    std::vector<int> seenEvents;
    std::vector<RoomKindEnum> visited;
    std::string battleState;
    bool legacyOffers = false;

    static SaveData start(RoleIdEnum role, std::uint32_t seed);
    void beginChapter(int number);
    bool enter(int id, const RouteMap& map);
    void complete();
    std::pair<EncounterIdEnum, std::uint32_t> encounter() const;
    std::vector<CardIdEnum> offers() const;
    std::vector<int> relicOffers() const;
    int battleGold() const;
    void rewardVictory();
    bool buy(int slot, int removeIndex = -1);
    bool canRewrite() const {
        constexpr int ALL_CHAPTERS = 0b111;
        return fragments == ALL_CHAPTERS && stories == ALL_CHAPTERS;
    }
    bool valid() const;
    std::string serialize() const;
    static SaveStatusEnum parse(const std::string& text, SaveData& out);
    static bool deserialize(const std::string& text, SaveData& out) {
        return parse(text, out) == SaveStatusEnum::OK;
    }
};
