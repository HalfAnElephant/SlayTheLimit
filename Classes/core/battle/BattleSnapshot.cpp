#include "core/battle/Battle.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

std::string Battle::snapshot() const {
    std::ostringstream out;
    out << "STLB 1 " << static_cast<int>(playerRole.getId()) << ' ';
    const auto writeCards = [&out](const std::vector<CardIdEnum>& cards) {
        out << cards.size() << ' ';
        for (CardIdEnum id : cards) out << static_cast<int>(id) << ' ';
    };
    out << field.turn << ' ' << resource << ' ' << subagent << ' '
        << firstSkill << ' ' << delayedBlock << ' ' << turnFlags << ' ' << clawdBonus << ' ';
    writeCards(drawPile); writeCards(hand); writeCards(discardPile);
    writeCards(exhaustPile); writeCards(powers); writeCards(sealedPile);
    out << field.nextEnergyLoss << ' ' << field.sealedUntil << ' ' << field.hasLastCard << ' '
        << static_cast<int>(field.lastCard) << ' ';
    out << playerRole.energy << ' ' << field.cardCounts[0].thisTurn << ' '
        << field.cardCounts[0].total << ' ' << getEnemyCount() << ' ';
    const auto sourceIndex = [this](const BaseRole* source) {
        if (!source) return -2;
        if (source == &playerRole) return -1;
        for (int i = 0; i < getEnemyCount(); ++i)
            if (source == &field.getEnemyAt(i)) return i;
        return -2;
    };
    const auto writeRole = [&out, &sourceIndex](const BaseRole& role) {
        out << static_cast<int>(role.id) << ' ' << role.maxHealth << ' '
            << role.health << ' ' << role.block << ' ';
        int count = 0;
        for (const Buff& buff : role.buffs) if (!buff.isExpired() && role.hasBuff(buff.getType())) ++count;
        out << count << ' ';
        for (const Buff& buff : role.buffs) {
            if (buff.isExpired() || !role.hasBuff(buff.getType())) continue;
            out << static_cast<int>(buff.type) << ' ' << buff.stacks << ' '
                << buff.freshStacks << ' ' << sourceIndex(buff.source) << ' ';
        }
    };
    writeRole(playerRole);
    for (Enemy* enemy : field.getEnemies()) {
        writeRole(*enemy);
        const Intent& i = enemy->intent;
        out << static_cast<int>(i.kind) << ' ' << i.value << ' ' << i.slot << ' '
            << static_cast<int>(i.buffType) << ' ' << i.selfTarget << ' '
            << i.block << ' ' << i.hits << ' ' << i.statusStacks << ' '
            << static_cast<int>(i.card) << ' ' << i.cardCount << ' '
            << static_cast<int>(i.monster) << ' '
            << std::quoted(i.label ? i.label : "") << ' '
            << (enemy->deathSummon ? static_cast<int>(*enemy->deathSummon) : -1) << ' ' << enemy->deathResolved << ' ';
        const auto state = enemy->getAIState();
        out << state.size() << ' ';
        for (int value : state) out << value << ' ';
    }
    out << log.size() << ' ';
    for (const auto& entry : log) out << std::quoted(entry) << ' ';
    out << randomEngine;
    return out.str();
}

bool Battle::readSnapshot(const std::string& data) {
    if (data.size() > 1024 * 1024) return false;
    std::istringstream in(data);
    std::string magic;
    int version, role;
    if (!(in >> magic >> version >> role) || magic != "STLB" || version != 1 ||
        role != static_cast<int>(playerRole.getId())) return false;
    const auto integer = [&in](int& value, int low, int high) {
        return static_cast<bool>(in >> value) && value >= low && value <= high;
    };
    const auto cards = [&in, &integer](std::vector<CardIdEnum>& pile) {
        int count;
        if (!integer(count, 0, 10000)) return false;
        pile.clear(); pile.reserve(count);
        for (int j = 0; j < count; ++j) {
            int id;
            if (!(in >> id)) return false;
            try { getCard(static_cast<CardIdEnum>(id)); } catch (...) { return false; }
            pile.push_back(static_cast<CardIdEnum>(id));
        }
        return true;
    };
    int first;
    if (!integer(field.turn, 1, 1000000) || !integer(resource, 0, 9) ||
        !integer(subagent, 0, 2) || !integer(first, 0, 1) ||
        !integer(delayedBlock, 0, 100000) || !integer(turnFlags, 0, 255) || !integer(clawdBonus, 0, 100000)) return false;
    firstSkill = first;
    if (!cards(drawPile) || !cards(hand) || hand.size() > MAX_HAND_SIZE ||
        !cards(discardPile) || !cards(exhaustPile) || !cards(powers) || !cards(sealedPile)) return false;
    if (drawPile.size() + hand.size() + discardPile.size() + exhaustPile.size() > 10000)
        return false;
    for (CardIdEnum id : powers) if (getCard(id).type != CardTypeEnum::POWER) return false;
    int hasLast, last;
    if (!integer(field.nextEnergyLoss, 0, 100000) || !integer(field.sealedUntil, 0, 1000002) ||
        !integer(hasLast, 0, 1) || !(in >> last)) return false;
    try { getCard(static_cast<CardIdEnum>(last)); } catch (...) { return false; }
    field.lastCard = static_cast<CardIdEnum>(last); field.hasLastCard = hasLast;
    int thisTurn, total, enemyCount;
    if (!integer(playerRole.energy, 0, 100000) || !integer(thisTurn, 0, 1000000) ||
        !integer(total, thisTurn, 1000000) || !integer(enemyCount, 1, 32)) return false;
    field.cardCounts[0] = {thisTurn, total};
    field.storage.clear(); field.byPosition.clear();
    // 恢复时先暂存来源编号，待相关角色都构造好再建立引用。直接保存旧进程的地址在下次启动时无效。
    // 局部类型限制在解析流程内，role 借用当前正在恢复的对象，不承担释放责任。
    struct PendingBuff { BaseRole* role; int type, stacks, fresh, source; };
    std::vector<PendingBuff> pending;
    const auto readRole = [&](BaseRole& unit, int id, int maximum) {
        int hp, block, count;
        if (id != static_cast<int>(unit.id) || maximum < 1 || maximum > 100000 ||
            !integer(hp, 0, maximum) || !integer(block, 0, 100000) ||
            !integer(count, 0, 64)) return false;
        unit.maxHealth = maximum; unit.health = hp; unit.block = block; unit.buffs.clear();
        std::vector<int> types;
        for (int j = 0; j < count; ++j) {
            int type, stacks, fresh, source;
            if (!integer(type, 0, static_cast<int>(BuffTypeEnum::COUNT) - 1) ||
                !integer(stacks, 0, MAX_BUFF_STACKS) || !integer(fresh, 0, stacks) ||
                !integer(source, -2, enemyCount - 1) ||
                std::find(types.begin(), types.end(), type) != types.end()) return false;
            types.push_back(type); pending.push_back({&unit, type, stacks, fresh, source});
        }
        return true;
    };
    int id, maximum;
    if (!(in >> id >> maximum) || maximum != playerRole.getMaxHealth() || !readRole(playerRole, id, maximum)) return false;
    for (int j = 0; j < enemyCount; ++j) {
        if (!(in >> id >> maximum) || !isKnownMonsterCode(id)) return false;
        Enemy& enemy = field.addEnemy(static_cast<RoleIdEnum>(id), j);
        if (!readRole(enemy, id, maximum)) return false;
        Intent intent;
        int kind, buff, self, card, monster, death, resolved, aiCount;
        std::string label;
        if (!integer(kind, 0, static_cast<int>(Intent::IntentTypeEnum::PRESSURE)) ||
            !integer(intent.value, 0, 100000) || !integer(intent.slot, 0, 100) ||
            !integer(buff, 0, static_cast<int>(BuffTypeEnum::COUNT) - 1) ||
            !integer(self, 0, 1) || !integer(intent.block, 0, 100000) ||
            !integer(intent.hits, 1, 100) || !integer(intent.statusStacks, 0, MAX_BUFF_STACKS) ||
            !(in >> card) || !integer(intent.cardCount, 0, 10000) || !(in >> monster) ||
            !(in >> std::quoted(label) >> death) || !integer(resolved, 0, 1)) return false;
        try { getCard(static_cast<CardIdEnum>(card)); } catch (...) { return false; }
        if (!isKnownMonsterCode(monster) || (death != -1 && !isKnownMonsterCode(death)))
            return false;
        intent.kind = static_cast<Intent::IntentTypeEnum>(kind);
        intent.buffType = static_cast<BuffTypeEnum>(buff); intent.selfTarget = self;
        intent.card = static_cast<CardIdEnum>(card); intent.monster = static_cast<MonsterIdEnum>(monster);
        if (!label.empty()) {
            // Only these labels are emitted by current enemies; reject arbitrary pointers/text.
            if (label == "沉睡") intent.label = "沉睡";
            else if (label == "眩晕") intent.label = "眩晕";
            else if (label == "蓄力") intent.label = "蓄力";
            else return false;
        }
        if (intent.kind == Intent::IntentTypeEnum::DEFEND && intent.slot >= enemyCount) return false;
        if (intent.kind == Intent::IntentTypeEnum::PRESSURE && (intent.slot > 7 || intent.slot == 6)) return false;
        enemy.intent = intent;
        enemy.deathResolved = resolved;
        enemy.deathSummon = death == -1 ? std::nullopt :
            std::optional<MonsterIdEnum>{static_cast<MonsterIdEnum>(death)};
        if (!integer(aiCount, 0, 16)) return false;
        std::vector<int> state(aiCount);
        for (int& value : state) if (!(in >> value)) return false;
        if (!enemy.restoreAIState(state)) return false;
    }
    for (const auto& b : pending) {
        BaseRole* source = b.source == -2 ? nullptr : b.source == -1 ? &playerRole :
            static_cast<BaseRole*>(&field.getEnemyAt(b.source));
        b.role->buffs.emplace_back(static_cast<BuffTypeEnum>(b.type), b.stacks, source);
        b.role->buffs.back().freshStacks = b.fresh;
    }
    int logs;
    if (!integer(logs, 0, 2048)) return false;
    log.clear();
    for (int j = 0; j < logs; ++j) {
        std::string entry;
        if (!(in >> std::quoted(entry)) || entry.size() > 4096) return false;
        log.push_back(std::move(entry));
    }
    if (!(in >> randomEngine)) return false;
    in >> std::ws;
    return in.eof();
}

// 先把外部数据读入临时战斗，再序列化核对。解析或比对失败时尚未改动当前战斗，避免一份坏档只恢复了一半。
bool Battle::restore(const std::string& data) {
    if (host || partner) return false;
    try {
        Battle candidate(RoleIdEnum::BIT_NIBBLER, {CardIdEnum::TOKEN_THROW}, 1, 0,
                         playerRole.getId());
        if (!candidate.readSnapshot(data) || candidate.snapshot() != data) return false;
        lastEnemyActions.clear();
        playerRole.maxHealth = candidate.playerRole.maxHealth;
        playerRole.health = candidate.playerRole.health;
        playerRole.block = candidate.playerRole.block;
        playerRole.energy = candidate.playerRole.energy;
        playerRole.buffs = std::move(candidate.playerRole.buffs);
        field.storage = std::move(candidate.field.storage);
        field.byPosition = std::move(candidate.field.byPosition);
        field.cardCounts = std::move(candidate.field.cardCounts);
        field.turn = candidate.field.turn;
        field.nextEnergyLoss = candidate.field.nextEnergyLoss;
        field.sealedUntil = candidate.field.sealedUntil;
        field.hasLastCard = candidate.field.hasLastCard;
        field.lastCard = candidate.field.lastCard;
        ++field.generation;
        // 移动 unique_ptr 保留堆上敌人的地址，玩家却仍是原战斗中的对象。指向临时玩家的来源指针必须改绑，否则函数退出后会悬空。
        const auto rebind = [&](BaseRole& unit) {
            for (Buff& buff : unit.buffs)
                if (buff.source == &candidate.playerRole) buff.source = &playerRole;
        };
        rebind(playerRole);
        for (Enemy* enemy : field.byPosition) rebind(*enemy);
        randomEngine = candidate.randomEngine;
        drawPile = std::move(candidate.drawPile); hand = std::move(candidate.hand);
        discardPile = std::move(candidate.discardPile); exhaustPile = std::move(candidate.exhaustPile);
        sealedPile = std::move(candidate.sealedPile);
        powers = std::move(candidate.powers); log = std::move(candidate.log);
        resource = candidate.resource; subagent = candidate.subagent;
        firstSkill = candidate.firstSkill; delayedBlock = candidate.delayedBlock;
        turnFlags = candidate.turnFlags; clawdBonus = candidate.clawdBonus;
        return true;
    } catch (...) { return false; }
}
