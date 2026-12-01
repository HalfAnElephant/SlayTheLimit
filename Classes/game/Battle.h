#pragma once

#include <random>

#include "Combatant.h"
#include "RunState.h"

/** @brief 负责单场战斗的回合推进、出牌结算、牌区流转和胜负判定。 */
class Battle {
   public:
    explicit Battle(const RunState& run,
                    unsigned seed = std::random_device{}());

    const Combatant& getPlayer() const { return player; }
    const Combatant& getEnemy() const { return enemy; }
    const char* getEnemyName() const { return encounter.name; }
    const EnemyAction& getEnemyIntent() const;
    const std::vector<Card>& getHand() const { return hand; }
    std::size_t getDrawCount() const { return drawPile.size(); }
    std::size_t getDiscardCount() const { return discardPile.size(); }
    int getEnergy() const { return energy; }
    int getTurn() const { return turn; }
    BattleOutcome getOutcome() const { return outcome; }
    const std::string& getLog() const { return log; }

    bool canPlay(std::size_t index) const;
    bool play(std::size_t index, bool targetEnemy);
    void endTurn();

   private:
    void startTurn();

    Combatant player;
    const EncounterConfig& encounter;
    Combatant enemy;
    std::mt19937 random;
    std::vector<Card> drawPile;
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    int energy = 0;
    int turn = 0;
    BattleOutcome outcome = BattleOutcome::Ongoing;
    std::string log;
};
