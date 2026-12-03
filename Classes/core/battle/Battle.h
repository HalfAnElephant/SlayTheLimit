#pragma once

#include "core/Enemy.h"
#include "core/cards/Card.h"

#include <cstddef>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

/**
 * @brief Battle 类表示一场战斗的状态和逻辑。
 * @details Battle
 类管理玩家角色和敌人的状态，包括血量、能量、手牌、弃牌堆等。它提供了尝试出牌和结束回合的功能，并在战斗结束时判断胜负。
 * @note Battle 类不处理图形界面和用户输入，这些由 BattleView 类负责。Battle
 类只关注战斗的核心逻辑和状态管理。
 */
class Battle {
   public:
    static constexpr int CARDS_PER_TURN = 5;  // 每回合初获得的卡牌数

    explicit Battle(RoleIdEnum enemyId = RoleIdEnum::NOISE_SWARM);
    Battle(RoleIdEnum enemyId,
           const std::vector<CardIdEnum>& deck,
           int startingHealth);
    static std::vector<CardIdEnum> createStarterDeck();

    const BasePlayerRole& getPlayer() const { return playerRole; }
    const BaseRole& getEnemy() const { return *enemy; }
    const Intent& getEnemyIntent() const {
        return enemyRole->getCurrentIntent();
    }
    const std::vector<CardIdEnum>& getHand() const { return hand; }
    bool isOver() const {
        return !getPlayer().isAlive() || !getEnemy().isAlive();
    }

    bool tryPlayCard(std::size_t handIndex);
    void endTurn();
    CardEffectEnum getCardEffect(std::size_t handIndex) const {
        if (handIndex >= hand.size()) {
            throw std::out_of_range("hand index out of range");
        }
        return getCard(hand[handIndex]).effect;
    }

   private:
    void startTurn();

    std::unique_ptr<BaseRole> player = createRole(RoleIdEnum::DEEP_SEEK);
    std::unique_ptr<BaseRole> enemy;
    Enemy* enemyRole = enemy->asEnemy();
    BasePlayerRole& playerRole = *player->asPlayer();
    std::mt19937 randomEngine{std::random_device{}()};
    std::vector<CardIdEnum> drawPile;
    std::vector<CardIdEnum> hand;
    std::vector<CardIdEnum> discardPile;
    BattleField field{{&playerRole}, {enemyRole}};
};
