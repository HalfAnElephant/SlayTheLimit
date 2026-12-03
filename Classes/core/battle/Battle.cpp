#include "core/battle/Battle.h"

#include <algorithm>

/**
 * @brief Battle 类的构造函数。
 * @details 洗好初始牌组后立即开始首回合。
 */
Battle::Battle(RoleIdEnum enemyId)
    : Battle(enemyId,
             createStarterDeck(),
             createRole(RoleIdEnum::DEEP_SEEK)->getMaxHealth()) {}

std::vector<CardIdEnum> Battle::createStarterDeck() {
    // shortcut: 原型牌组使用八张基础牌，接入角色专属牌后换成正式牌组。
    std::vector<CardIdEnum> deck(4, CardIdEnum::TOKEN_THROW);
    deck.insert(deck.end(), 4, CardIdEnum::ANALYZE_AND_DEFEND);
    return deck;
}

Battle::Battle(RoleIdEnum enemyId,
               const std::vector<CardIdEnum>& deck,
               int startingHealth)
    : enemy(createRole(enemyId)), drawPile(deck) {
    if (!enemyRole || deck.empty() || startingHealth <= 0) {
        throw std::invalid_argument(
            "Battle requires an enemy, a deck and positive health");
    }
    playerRole.takeDamage(playerRole.getMaxHealth() - startingHealth);
    std::shuffle(drawPile.begin(), drawPile.end(), randomEngine);
    startTurn();
}

/**
 * @brief 尝试使用手牌中的卡牌。
 * @param handIndex 手牌索引，表示要使用的卡牌在手牌中的位置。
 * @return 如果成功使用卡牌，返回 true；否则返回 false。
 * @details 战斗已结束、索引越界或能量不足时，出牌失败。
 */
bool Battle::tryPlayCard(std::size_t handIndex) {
    if (isOver() || handIndex >= hand.size()) {
        return false;
    }

    const CardIdEnum id = hand[handIndex];
    const Card& card = getCard(id);
    if (!playerRole.spendEnergy(card.cost)) {
        return false;  // 如果玩家没有足够的能量，出牌失败
    }

    hand.erase(hand.begin() + handIndex);  // 使用手牌
    switch (card.effect) {
        case CardEffectEnum::DAMAGE:
            enemy->takeDamage(card.amount);
            break;
        case CardEffectEnum::BLOCK:
            playerRole.addBlock(card.amount);
            break;
    }
    discardPile.push_back(id);
    return true;
}

/**
 * @brief 结束当前回合。
 * @details 弃掉剩余手牌，结算敌人意图。玩家存活时进入下一回合。
 * @note 战斗结束后调用此函数无效。
 */
void Battle::endTurn() {
    if (isOver()) {
        return;
    }

    discardPile.insert(discardPile.end(), hand.begin(), hand.end());
    hand.clear();
    // 敌人的格挡保留到下一次敌方行动。
    enemyRole->clearBlock();
    enemyRole->takeTurn(field);
    if (playerRole.isAlive()) {
        ++field.turn;
        startTurn();
    }
}

/**
 * @brief 开始新的一回合。
 * @details 清除格挡、回满能量，然后抽取至多 CARDS_PER_TURN 张牌。
 * @note 抽牌堆用尽时洗入弃牌堆。两堆均为空时停止抽牌。
 */
void Battle::startTurn() {
    playerRole.clearBlock();
    playerRole.resetEnergy();
    enemyRole->rollIntent(field.turn);
    for (int drawn = 0; drawn < CARDS_PER_TURN; ++drawn) {
        if (drawPile.empty()) {
            drawPile.swap(discardPile);
            std::shuffle(drawPile.begin(), drawPile.end(), randomEngine);
        }
        if (drawPile.empty()) {
            break;
        }
        hand.push_back(drawPile.back());
        drawPile.pop_back();
    }
}
