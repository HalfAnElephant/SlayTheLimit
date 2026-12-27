#pragma once
// 路线测试关注生成结果的约束。固定种子便于复现，检查连通性比依赖屏幕上的线条位置更直接。

#include "contents/RouteMapContent.h"
#include "save/SaveData.h"

inline void runRouteCases() {
    using Kind = RoomKindEnum;
    using Position = SavePositionEnum;
    using Status = SaveStatusEnum;
    constexpr std::array bosses = {EncounterIdEnum::GATEKEEPER, EncounterIdEnum::CURATOR,
        EncounterIdEnum::QUOTA_AUDITOR, EncounterIdEnum::THE_LIMIT};
    const auto roundTrip = [](const SaveData& data) {
        SaveData restored;
        const auto text = data.serialize();
        require(SaveData::deserialize(text, restored) && restored.serialize() == text,
                "checkpoint restores without rewriting state");
        return restored;
    };
    bool checkedShop = false, checkedEvent = false, checkedReward = false;
    int variable = 0;
    for (int seed = 0; seed < 1000; ++seed) {
        const RouteMap map(seed, 0);
        constexpr int count = RouteMap::STANDARD_FLOORS * RouteMap::LANES;
        std::array<int, count> minimum{}, maximum{};
        bool shop = false, elite = false;
        for (int id = count - 1; id >= 0; --id) {
            auto kind = map.room(id).kind;
            if (kind == Kind::INACTIVE) continue;
            const int row = id / RouteMap::LANES;
            if (row < 5) require(kind != Kind::ELITE && kind != Kind::REST, "early route constraints");
            if (row == 8) require(kind == Kind::TREASURE, "guaranteed treasure");
            if (row == 14) require(kind == Kind::REST, "rest before boss");
            shop |= kind == Kind::SHOP;
            elite |= kind == Kind::ELITE;
            const auto next = map.destinations(id);
            require(next.empty() == (kind == Kind::REWARD), "only reward ends a main chapter");
            minimum[id] = next.empty() ? 1 : count;
            maximum[id] = 1;
            for (int target : next) {
                require(target > id && map.room(target).kind != Kind::INACTIVE, "edge leads to visible room");
                const int nextRow = target / RouteMap::LANES;
                for (int fixed : {8, 14, 15}) require(row >= fixed || nextRow <= fixed, "mandatory room not skipped");
                minimum[id] = std::min(minimum[id], minimum[target]+1);
                maximum[id] = std::max(maximum[id], maximum[target]+1);
            }
        }
        require(shop && elite, "shop and elite available");
        int low = count, high = 0;
        for (int start : map.destinations(-1)) {
            low = std::min(low, minimum[start]);
            high = std::max(high, maximum[start]);
        }
        variable += low < high;
    }
    require(variable > 990, "alternative routes differ in length");
    for (int seed = 0; seed < 12; ++seed) {
        auto data = SaveData::start(static_cast<RoleIdEnum>(seed % 3), seed);
        require(!data.canRewrite(), "fresh run has no fragments");
        for (int chapter = 0; chapter < 4; ++chapter) {
            data.beginChapter(chapter);
            const RouteMap map(seed, chapter);
            if (chapter == 3) {
                data.position = Position::GATE;
                data = roundTrip(data);
                require(data.canRewrite(), "stories and fragments unlock final choice");
                data.position = Position::MAP;
            }
            for (;;) {
                const auto next = map.destinations(data.route.empty() ? -1 : data.route.back());
                require(!next.empty() && !data.enter(-1, map), "cannot enter invalid node");
                require(data.enter(next.front(), map) && !data.enter(next.front(), map), "enter exactly once");
                const auto kind = data.visited.back();
                data = roundTrip(data);
                if (kind == Kind::REWARD) {
                    data.stories |= 1 << chapter;
                    data.fragments |= 1 << chapter;
                    break;
                }
                if (data.position == Position::BATTLE) {
                    const auto [id, battleSeed] = data.encounter();
                    if (kind == Kind::BOSS) require(bosses[chapter] == id, "map and boss agree");
                    if (!checkedReward) {
                        Battle battle(id, data.deck, data.health, battleSeed, data.role);
                        battle.endTurn();
                        data.battleState = battle.snapshot();
                        data = roundTrip(data);
                        require(data.encounter() == std::make_pair(id,battleSeed), "encounter retained");
                        data.battleState.clear();
                        checkedReward = true;
                    }
                    if (chapter == 3 && kind == Kind::BOSS) {
                        data.position = Position::ENDING;
                        data = roundTrip(data);
                        data.stories &= ~1;
                        require(!data.canRewrite(), "missing story locks true ending");
                        break;
                    }
                    data.credits += 17;
                    data.position = Position::REWARD;
                    if (chapter == 0 && data.route.empty()) {
                        auto old = data.serialize();
                        old[4] = '2';
                        SaveData legacy;
                        require(SaveData::deserialize(old, legacy) && legacy.legacyOffers, "load version 2");
                        for (auto id : roundTrip(legacy).offers()) {
                            require(id != CardIdEnum::FOCUSED_STRIKE && id != CardIdEnum::SAFE_STEP &&
                                    !(id > CardIdEnum::USER_ANGRY && id < CardIdEnum::DEEPSEEK_END) &&
                                    !(id > CardIdEnum::GPT_QUOTA_ALARM && id < CardIdEnum::GPT_END),
                                    "old room excludes new cards");
                        }
                        legacy.complete();
                        require(!roundTrip(legacy).legacyOffers, "upgrade after leaving old room");
                    }
                    const auto offers = data.offers();
                    const auto reward = roundTrip(data);
                    require(reward.offers() == offers && data.credits == reward.credits,
                            "pending reward neither rerolls nor reissues coins");
                    data.deck.push_back(offers.front());
                } else if (kind == Kind::SHOP && !checkedShop) {
                    data.credits = 0;
                    require(!data.buy(0) && data.purchases == 0, "unaffordable purchase rejected");
                    data.credits = 300;
                    const auto cards = data.offers();
                    require(data.buy(0) && data.deck.back() == cards[0] && data.buy(2) &&
                            data.buy(3) && !data.buy(4) && data.buy(4, 0), "multiple shop transactions");
                    data = roundTrip(data);
                    require(!data.buy(0) && !data.buy(4, 1) && data.credits == 80 &&
                            data.hotfixes == 1 && data.modules == 1, "stock survives reload");
                    checkedShop = true;
                } else if (kind == Kind::UNKNOWN) {
                    require(EVENTS[data.eventIndex].chapter == chapter ||
                            EVENTS[data.eventIndex].chapter == -1, "event belongs to chapter");
                    checkedEvent = true;
                } else if (kind == Kind::REST) {
                    data.deck.front() = upgradeCard(data.deck.front());
                }
                data.complete();
                data = roundTrip(data);
            }
        }
    }
    require(checkedReward && checkedEvent && checkedShop, "fixtures cover room transitions");
    auto output = SaveData::start(RoleIdEnum::GPT, 0xffffffffu);
    auto original = output.serialize();
    require(SaveData::parse("save.position=0", output) == Status::INCOMPATIBLE &&
            SaveData::parse("STL 99", output) == Status::INCOMPATIBLE, "version mismatch");
    for (auto input : {original + "x", original.substr(0, original.size()-1), std::string("STL 2 -1")})
        require(SaveData::parse(input, output) == Status::DAMAGED, "damaged data rejected");
    for (int i = 0; i < 6; ++i) {
        auto bad = output;
        if (i == 0) bad.pendingFloor = 999;
        if (i == 1) bad.deck[0] = static_cast<CardIdEnum>(-1);
        if (i == 2) bad.route.push_back(12345);
        if (i == 3) bad.position = Position::REWARD;
        if (i == 4) bad.stories = 7;
        if (i == 5) bad.visited.push_back(Kind::BOSS);
        require(!SaveData::deserialize(bad.serialize(), output) && output.serialize() == original,
                "contradictions rejected without changing output");
    }
}
