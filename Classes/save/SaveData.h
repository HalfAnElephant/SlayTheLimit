#pragma once

#include "core/Relic.h"

#include "core/cards/Card.h"
#include "core/roles/BaseRole.h"
#include "core/route/EncounterDirector.h"
#include "core/route/RouteMap.h"

// 描述恢复后应回到哪个交互阶段，尤其要区分刚打完战斗与已经领取奖励。
enum class SavePositionEnum { MAP, ROOM, BATTLE, REWARD, GATE, ENDING };
// 保存失败原因可以让界面分别处理无档、坏档和存储不可用，单个 bool 无法区分这些情况。
enum class SaveStatusEnum { OK, MISSING, INCOMPATIBLE, DAMAGED, UNAVAILABLE };

// 主线存档。地图由种子重建，只记下已走的通道和实际揭示的房型。
// 存档跨越场景和进程，保存的是可重新解释的数据。把进度与引擎节点分开，读取时不需要原场景仍然存在。
// 公开字段便于解析和组装，也意味着类型本身不能保证所有字段组合都合法，使用外部存档前仍要验证范围和阶段。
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
    bool complete(int openingChoice = -1);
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

   private:
    bool applyOpening(int index);
    std::string serializeVersion(int version) const;
};
