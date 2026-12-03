#pragma once

#include "core/roles/enemies/Enemy.h"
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

    // 默认遭遇是 1111 比特啃咬虫；等遭遇系统接进来后由路线决定具体怪物。
    explicit Battle(RoleIdEnum enemyId = RoleIdEnum::BIT_NIBBLER);
    Battle(RoleIdEnum enemyId, const std::vector<CardIdEnum>& deck, int startingHealth);
    Battle(Battle&&) = delete;  // field 指向本对象的弃牌堆和随机源。
    static std::vector<CardIdEnum> createStarterDeck();

    const BasePlayerRole& getPlayer() const { return playerRole; }
    const BaseRole& getEnemy() const { return *enemy; }
    const Intent& getEnemyIntent() const {
        return enemyRole->getCurrentIntent();
    }
    const std::vector<CardIdEnum>& getHand() const { return hand; }

    // 消耗堆：本场战斗中已被消耗的牌，不参与任何洗牌。
    const std::vector<CardIdEnum>& getExhaustPile() const { return exhaustPile; }

    // 消耗堆张数。「陈年旧案」「契约终章」这类牌要靠它算数值，
    // 所以单独开一个只读数字接口，调用方不用去碰容器。
    int getExhaustCount() const { return static_cast<int>(exhaustPile.size()); }
    bool isOver() const {
        if (!getPlayer().isAlive()) {
            return true;  // 玩家倒下，战斗立刻结束
        }
        // 只要还有一只敌人活着，战斗就没结束。不能只看 0 号位，
        // 否则打多敌人时先杀掉主目标就会误判胜利。
        for (const Enemy* foe : field.enemies) {
            if (foe != nullptr && foe->isAlive()) {
                return false;
            }
        }
        return true;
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

    // 消耗堆。单独放一个容器，而不是和弃牌堆混在一起：
    // 「抽牌堆空了把弃牌堆洗回来」那句只 swap drawPile 和 discardPile，
    // 消耗堆天然被排除在外，不需要额外写判断。
    std::vector<CardIdEnum> exhaustPile;

    BattleField field{{&playerRole}, {enemyRole}, 1, &discardPile, &randomEngine};
};
