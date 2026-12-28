#include "core/DuoGame.h"
#include "core/DuoRandom.h"

namespace {
void appendWord(std::string& data, unsigned value) {
    for (int shift : {24, 16, 8, 0}) data.push_back(static_cast<char>(value >> shift));
}

unsigned readWord(std::string_view data) {
    unsigned value = 0;
    for (unsigned char byte : data.substr(0, 4)) value = (value << 8) | byte;
    return value;
}
}

void DuoGame::start(bool practice, unsigned initialSeed) {
    *this = DuoGame{};
    seed = initialSeed;
    training = practice;
    history.push_back(training ? 'T' : 'X');
    appendWord(history, seed);
}

void DuoGame::startFight() {
    phase = PhaseEnum::FIGHT;
    auto& a = runs[0];
    auto& b = runs[1];
    EncounterDirector director(a.seed, stage / 3);
    auto encounter = training ? EncounterIdEnum::LONE_NIBBIT :
        stage == 9 || stage % 3 == 2 ? director.getBoss() :
        stage % 3 == 1 ? director.nextElite() : director.nextCombat();
    leader = std::make_unique<Battle>(encounter, a.deck, a.health, director.nextBattleSeed(), a.role, a.relics);
    players[0] = leader.get();
    players[1] = &leader->addPartner(b.role, b.deck, b.health, director.nextBattleSeed(), b.relics);
    for (int i : {0, 1}) {
        players[i]->applyModule(runs[i].modules);
        locked[i] = false;
    }
}

int DuoGame::rewardRelic(int seat) const {
    DuoRandom deterministic;
    auto pool = runs[seat].relicOffers();
    return pool.front() == static_cast<int>(RelicIdEnum::WALLET) ? pool.at(1) : pool.front();
}

unsigned DuoGame::command(ActionEnum action, int index, int target, int choice) {
    return (static_cast<unsigned>(action) << 24) | (static_cast<unsigned>(index) << 16) |
           (static_cast<unsigned>(target) << 8) | static_cast<unsigned>(choice + 1);
}

bool DuoGame::apply(int seat, unsigned value) {
    // 席位由连接决定。最高位只用于房主写入的历史记录，客户端指令不能携带它。
    if (seat < 0 || seat > 1 || history.empty() || history.size() + 4 > MAX_STATE) return false;
    DuoRandom deterministic;
    const auto action = static_cast<ActionEnum>(value >> 24);
    const int index = (value >> 16) & 255;
    const int target = (value >> 8) & 255;
    const int choice = static_cast<int>(value & 255) - 1;
    if (action != ActionEnum::PLAY && (target || choice != -1)) return false;
    if (phase == PhaseEnum::ROLES) {
        if (action == ActionEnum::ROLE && !locked[seat] && index < 3) roles[seat] = index;
        else if (action == ActionEnum::READY && !index) {
            locked[seat] = !locked[seat];
            if (locked[0] && locked[1]) {
                for (int i : {0, 1}) runs[i] = SaveData::start(ROLES[roles[i]], seed + i);
                startFight();
            }
        } else return false;
    } else if (phase == PhaseEnum::FIGHT) {
        if (action == ActionEnum::END_TURN && !index) players[seat]->endTurn();
        else if (action != ActionEnum::PLAY || !players[seat]->tryPlayCard(index, target, choice)) return false;
        if (leader->isOver()) {
            phase = leader->isDefeated() || training || stage == 9 ? PhaseEnum::FINISHED : PhaseEnum::REWARD;
            for (auto& run : runs) {
                run.chapter = stage / 3;
                run.pendingFloor = stage;
                run.visited = {stage % 3 == 0 ? RoomKindEnum::COMBAT : stage % 3 == 1 ?
                               RoomKindEnum::ELITE : RoomKindEnum::BOSS};
            }
        }
    } else if (phase == PhaseEnum::REWARD && action == ActionEnum::REWARD && !locked[seat] && index <= 3) {
        auto& run = runs[seat];
        if (index) run.deck.push_back(run.offers().at(index - 1));
        run.health = players[seat]->getPlayer().getHealth();
        run.position = SavePositionEnum::BATTLE;
        run.rewardVictory();
        if (stage % 3) run.relics.owned.set(rewardRelic(seat));
        if (stage % 3 == 2) run.health = run.maxHealth;
        locked[seat] = true;
        if (locked[0] && locked[1]) { ++stage; startFight(); }
    } else return false;
    appendWord(history, value | (static_cast<unsigned>(seat) << 31));
    return true;
}

bool DuoGame::sync(std::string_view data) {
    if (data.size() < 5 || data.size() > MAX_STATE || (data.size() - 5) % 4 ||
        (data[0] != 'T' && data[0] != 'X')) return false;
    // 只重放尚未确认的操作。新加入或换局时从双人局种子重建。
    if (history.empty() || !data.starts_with(history)) start(data[0] == 'T', readWord(data.substr(1)));
    while (history.size() < data.size()) {
        const auto word = readWord(data.substr(history.size()));
        if (!apply(word >> 31, word & 0x7fffffffu)) return false;
    }
    return true;
}
