#include "Battle.h"

Battle::Battle(const RunState& run, unsigned seed)
    : player(run.getCurrentQuota()),
      encounter(getNoiseEncounter()),
      enemy(encounter.quota),
      random(seed),
      drawPile(run.getKeepCard()) {
    // shortcut: 联调版用基础牌替代两张专属牌，接入推演和代理机制后移除。
    for (auto& card : drawPile) {
        if (card.getDefinitionID() == DeepThought) {
            card = Card(TokenThrow, card.isUpgraded());
        } else if (card.getDefinitionID() == DelegateTask) {
            card = Card(AnalyzeAndDefend, card.isUpgraded());
        }
    }
    std::shuffle(drawPile.begin(), drawPile.end(), random);
    log = "请求噪声团挡住了队列。";
    startTurn();
}

const EnemyAction& Battle::getEnemyIntent() const {
    return encounter.actions[(turn - 1) % encounter.actions.size()];
}

void Battle::startTurn() {
    ++turn;
    player.clearCache();
    energy = 3;
    for (int drawn = 0; drawn < 5; ++drawn) {
        if (drawPile.empty()) {
            drawPile.swap(discardPile);
            std::shuffle(drawPile.begin(), drawPile.end(), random);
        }
        if (drawPile.empty()) {
            break;
        }
        hand.push_back(drawPile.back());
        drawPile.pop_back();
    }
}

bool Battle::canPlay(std::size_t index) const {
    if (outcome != BattleOutcome::Ongoing || index >= hand.size()) {
        return false;
    }
    const auto& card = getCardConfig(hand[index]);
    return card.effect != CardEffect::Unplayable && card.cost <= energy;
}

/**
 * @brief
 * 结算一张手牌的效果，若是攻击牌则需要指定目标为敌方，否则只能打出给自己。
 * @param index 手牌索引
 * @param targetEnemy 是否目标为敌方
 */

bool Battle::play(std::size_t index, bool targetEnemy) {
    if (!canPlay(index)) {
        return false;
    }
    const auto& config = getCardConfig(hand[index]);
    const bool attacks = config.effect == CardEffect::Attack;
    if (targetEnemy != attacks) {
        return false;
    }

    const int amount = config.getAmount(hand[index]);
    energy -= config.cost;
    log = std::string(config.name) + " · 消耗 " + std::to_string(config.cost) +
          " 算力，";
    if (attacks) {
        const int lost = enemy.takeDamage(amount);
        log += "敌方失去 " + std::to_string(lost) + " 额度";
    } else {
        player.gainCache(amount);
        log += "获得 " + std::to_string(amount) + " 缓存";
    }
    discardPile.push_back(hand[index]);
    hand.erase(hand.begin() + index);
    if (enemy.getQuota() == 0) {
        outcome = BattleOutcome::Victory;
    }
    return true;
}

void Battle::endTurn() {
    if (outcome != BattleOutcome::Ongoing) {
        return;
    }
    discardPile.insert(discardPile.end(), hand.begin(), hand.end());
    hand.clear();
    energy = 0;
    enemy.clearCache();
    const auto& action = getEnemyIntent();
    const int lost = player.takeDamage(action.damage);
    log = std::string(getEnemyName()) + " · 攻击 " +
          std::to_string(action.damage) + "，我方失去 " + std::to_string(lost) +
          " 额度";
    if (player.getQuota() == 0) {
        outcome = BattleOutcome::Defeat;
        return;
    }
    if (action.addsNoise) {
        discardPile.emplace_back(RequestNoise);
        log += "，请求噪声进入弃牌堆";
    }
    startTurn();
}
