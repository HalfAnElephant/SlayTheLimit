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
    {
        const auto deck = Battle::createStarterDeck(RoleIdEnum::CLAUDE);
        RelicBag bag;
        bag.owned.set(static_cast<int>(RelicIdEnum::CLOCK));
        bag.owned.set(static_cast<int>(RelicIdEnum::PREFETCH));
        Battle battle(EncounterIdEnum::CUBEX_CONSTRUCT, deck, 72, 73, RoleIdEnum::CLAUDE, bag);
        for (int turn = 1; turn <= 6; ++turn) {
            require(battle.getTurn() == turn && battle.getPlayer().getEnergy() == 3 + (turn % 3 == 0) &&
                    battle.getHand().size() == 5 + (turn % 2 == 0), "periodic relics stack on turn six");
            if (turn == 3) {
                const auto snapshot = battle.snapshot();
                require(battle.restore(snapshot) && battle.snapshot() == snapshot, "restore keeps relic timing");
            }
            if (turn < 6) battle.endTurn();
        }
    }
    {
        auto run = SaveData::start(RoleIdEnum::CLAUDE, 41);
        run.relics.owned.set();
        require(roundTrip(run).relicOffers().empty(), "full bag cannot roll duplicates");
        auto bad = run.serialize();
        bad.at(bad.find("111111111111")) = 'x';
        require(!SaveData::deserialize(bad, run), "reject malformed relic mask");
        const RouteMap map(run.seed, 0);
        require(run.enter(map.destinations(-1).front(), map) && run.complete(1), "take module");
        require(run.enter(map.destinations(run.route.back()).front(), map), "enter relic battle");
        auto [id, seed] = run.encounter();
        Battle battle(id, run.deck, run.health, seed, run.role, run.relics);
        const auto& hero = battle.getPlayer();
        require(battle.getHand().size() == 7 && hero.getEnergy() == 4 && hero.getBlock() == 7 &&
                hero.hasBuff(BuffTypeEnum::STRENGTH) && hero.hasBuff(BuffTypeEnum::DEXTERITY) &&
                hero.hasBuff(BuffTypeEnum::ARTIFACT) && hero.getBuffStacks(BuffTypeEnum::THORNS) == 2,
                "opening relic effects");
        run.battleState = battle.snapshot();
        run = roundTrip(run);
        require(battle.restore(run.battleState) && battle.snapshot() == run.battleState, "no double opener");
        battle.endTurn();
        require(hero.getBlock() == hero.blockGain(2) && battle.getHand().size() == 6, "recurring relics");
        battle.endTurn();
        require(hero.getEnergy() == 4, "third turn energy");
        run.health -= 2;
        run.rewardVictory();
        run.rewardVictory();
        require(run.health == run.maxHealth && run.credits == 124 && roundTrip(run).battleState.empty(),
                "healing capped, victory paid once");
        run.complete();
        run.beginChapter(1);
        require(run.relics.owned.all(), "relics persist between chapters");
    }
    {
        const std::vector<CardIdEnum> attacks(10, CardIdEnum::CLAUDE_STRIKE);
        Battle host(EncounterIdEnum::LONE_NIBBIT, attacks, 72, 123, RoleIdEnum::CLAUDE);
        Battle& guest = host.addPartner(RoleIdEnum::GPT, Battle::createStarterDeck(RoleIdEnum::GPT), 60, 42);
        const auto guestHand = guest.getHand();
        require(&host.getPlayer() != &guest.getPlayer() && &guest.getEnemy() == &host.getEnemy(),
                "distinct roles on one field");
        require(host.tryPlayCard(0) && guest.getHand() == guestHand && guest.getPlayer().getEnergy() == 3 &&
                guest.getCardsPlayedThisTurn() == 0, "independent cards, energy and counters");
        host.endTurn();
        require(host.isReady() && !host.tryPlayCard(0) && guest.getTurn() == 1, "wait for partner");
        host.endTurn();
        require(!host.isReady(), "cancel ready");
        guest.endTurn();
        host.endTurn();
        require(host.getTurn() == 2 && guest.getTurn() == 2 && !guest.isReady() && !host.isReady() &&
                guest.getHand().size() == 5 && host.getHand().size() == 5, "one enemy phase, two hands");
        require(guest.tryPlayCard(0) && host.getHand().size() == 5, "guest can act first");
    }
    {
        const auto deck = Battle::createStarterDeck(RoleIdEnum::GPT);
        Battle host(EncounterIdEnum::CURATOR, deck, 60, 13, RoleIdEnum::GPT);
        auto& guest = host.addPartner(RoleIdEnum::GPT, deck, 60, 21);
        host.endTurn();
        guest.endTurn();
        require(host.getHand().front() == CardIdEnum::WOUND && guest.getHand().front() == CardIdEnum::WOUND,
                "both draw piles receive pressure");
        guest.endTurn();
        host.endTurn();
        require(host.getSealedPile().size() == 1 && guest.getSealedPile().size() == 1, "seal separately");
        guest.endTurn();
        host.endTurn();
        require(host.getSealedPile().empty() && guest.getSealedPile().empty(), "unseal both piles");
    }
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
            const int row = id / RouteMap::LANES - 1;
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
                const int nextRow = target / RouteMap::LANES - 1;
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
            const auto starts = map.destinations(-1);
            require(starts.size() == 1 && starts.front() == RouteMap::BOSS_LANE &&
                    map.room(starts.front()).kind == Kind::START, "single central start");
            const auto branches = map.destinations(starts.front());
            require((chapter == 3 ? branches.size() == 1 : branches.size() >= 2) &&
                    !data.enter(branches.front(), map), "must visit start first");
            require(data.enter(starts.front(), map), "enter opening");
            data = roundTrip(data);
            require(!data.complete(-1) && !data.complete(3), "reject invalid choices");
            const auto before = data;
            const int choice = seed % 3;
            const auto& reward = OPENINGS[chapter].choices[choice];
            require(data.complete(choice) && !data.complete(choice), "one opening reward");
            data = roundTrip(data);
            require(data.credits == before.credits + reward.credits && data.health == before.health - reward.cost &&
                    data.modules == before.modules + reward.modules && data.hotfixes == before.hotfixes + reward.hotfixes &&
                    data.seenEvents == before.seenEvents && !data.enter(starts.front(), map), "opening effects persist");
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
                    if (chapter == 0 && data.route.size() == 1) {
                        const auto old = "STL 2 3 " + std::to_string(seed) + " " +
                            std::to_string(static_cast<int>(data.role)) + " 0 " + std::to_string(data.maxHealth) +
                            " " + std::to_string(data.health) + " 116 0 0 0 0 0 0 " + std::to_string(data.pendingLane) +
                            " -1 1 " + std::to_string(static_cast<int>(data.deck.front())) + " 0 1 1 0 \"\"";
                        SaveData legacy;
                        require(SaveData::deserialize(old, legacy) && legacy.legacyOffers, "load version 2");
                        require(legacy.route == data.route && legacy.pendingFloor == 1, "migrate first battle");
                        auto previous = legacy;
                        previous.pendingFloor = 0;
                        previous.visited = {Kind::COMBAT};
                        require(legacy.offers() == previous.offers(), "migration preserves reward seed");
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
                    const int modules = data.modules, hotfixes = data.hotfixes;
                    data.credits = 0;
                    require(!data.buy(0) && data.purchases == 0, "unaffordable purchase rejected");
                    data.credits = 300;
                    const auto cards = data.offers();
                    require(data.buy(0) && data.deck.back() == cards[0] && data.buy(2) &&
                            data.buy(3) && !data.buy(4) && data.buy(4, 0), "multiple shop transactions");
                    data = roundTrip(data);
                    require(!data.buy(0) && !data.buy(4, 1) && data.credits == 80 &&
                            data.hotfixes == hotfixes + 1 && data.modules == modules + 1, "stock survives reload");
                    auto legacy = data;
                    legacy.legacyOffers = true;
                    require(legacy.buy(5) && roundTrip(legacy).legacyOffers, "legacy shop keeps original card stock");
                    const auto relic = data.relicOffers().front();
                    require(data.buy(5) && data.credits == 0 && data.relics.owned[relic], "buy offered relic");
                    data = roundTrip(data);
                    data.credits = 500;
                    require(!data.buy(5) && data.relics.owned.count() == 1, "no repeated purchase");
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
