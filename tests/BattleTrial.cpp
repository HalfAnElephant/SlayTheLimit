#include "game/Battle.h"

#include <cassert>
#include <iostream>

int findCard(const Battle& battle, CardID id) {
    const auto& hand = battle.getHand();
    for (std::size_t i = 0; i < hand.size(); ++i) {
        if (hand[i].getDefinitionID() == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void win(Battle& battle) {
    for (int turn = 0; turn < 12 && battle.getOutcome() == BattleOutcome::Ongoing; ++turn) {
        for (std::size_t index = 0; index < battle.getHand().size();) {
            const auto& card = getCardConfig(battle.getHand()[index]);
            if (card.effect == CardEffect::Attack && battle.play(index, true)) {
                continue;
            }
            ++index;
        }
        battle.endTurn();
    }
    assert(battle.getOutcome() == BattleOutcome::Victory);
}

int main() {
    RunState run(RoleID::DeepSeek);
    assert(run.getCurrentQuota() == 72 && run.getKeepCard().size() == 10);

    const Card upgradedAttack(TokenThrow, true);
    assert(getCardConfig(upgradedAttack).getAmount(upgradedAttack) == 9);

    Battle battle(run, 42);
    Battle replay(run, 42);
    assert(battle.getHand().size() == 5 && battle.getEnergy() == 3);
    for (std::size_t i = 0; i < battle.getHand().size(); ++i) {
        assert(battle.getHand()[i].getDefinitionID() == replay.getHand()[i].getDefinitionID());
    }
    const int attack = findCard(battle, TokenThrow);
    assert(attack >= 0 && !battle.play(attack, false));
    assert(battle.getEnergy() == 3 && battle.getHand().size() == 5);
    assert(battle.play(attack, true));
    assert(battle.getEnemy().getQuota() == 18 && battle.getEnergy() == 2);
    assert(battle.play(findCard(battle, AnalyzeAndDefend), false));
    assert(battle.getPlayer().getCache() == 5 && battle.getEnergy() == 1);
    assert(battle.getEnemyIntent().damage == 6);
    battle.endTurn();
    assert(battle.getPlayer().getQuota() == 71 && battle.getPlayer().getCache() == 0);
    assert(battle.getEnergy() == 3 && battle.getEnemyIntent().addsNoise);
    battle.endTurn();
    assert(battle.getEnemyIntent().damage == 6 && !battle.getEnemyIntent().addsNoise);
    assert(battle.getDrawCount() == 6 && battle.getDiscardCount() == 0);
    for (int turn = 0; turn < 2 && findCard(battle, RequestNoise) < 0; ++turn) {
        battle.endTurn();
    }
    const int noise = findCard(battle, RequestNoise);
    assert(noise >= 0 && !battle.canPlay(noise) && !battle.play(noise, false));
    win(battle);
    assert(!battle.play(0, true));

    assert(!run.submitVictory(0, BattleOutcome::Ongoing, 72));
    assert(run.submitVictory(0, battle.getOutcome(), battle.getPlayer().getQuota()));
    const auto offered = run.getNode()->rewards;
    assert(!run.submitVictory(0, battle.getOutcome(), battle.getPlayer().getQuota()));
    assert(!run.finishReward(3) && run.hasReward());
    assert(run.getNode()->rewards == offered && run.getCredits() == 12);
    assert(run.finishReward(0));
    assert(run.getKeepCard().size() == 11 && run.getKeepCard().back().getDefinitionID() == BreakDown);
    assert(!run.submitVictory(0, battle.getOutcome(), battle.getPlayer().getQuota()));

    Battle second(run, 42);
    assert(second.getPlayer().getQuota() == battle.getPlayer().getQuota());
    assert(second.getPlayer().getCache() == 0 && second.getDrawCount() == 6);
    assert(findCard(second, RequestNoise) < 0);
    bool sawReward = false;
    for (int turn = 0; turn < 3; ++turn) {
        sawReward = sawReward || findCard(second, BreakDown) >= 0;
        second.endTurn();
    }
    assert(sawReward);
    win(second);
    assert(run.submitVictory(1, second.getOutcome(), second.getPlayer().getQuota()));
    assert(run.finishReward(-1));
    assert(run.getCredits() == 24 && run.getKeepCard().size() == 11 && !run.getNode());
    assert(!run.finishReward(-1));

    Battle loss(RunState(RoleID::DeepSeek), 42);
    for (int turn = 0; turn < 20; ++turn) {
        loss.endTurn();
    }
    assert(loss.getOutcome() == BattleOutcome::Defeat && loss.getPlayer().getQuota() == 0);
    assert(!loss.play(0, true));
    std::cout << "Battle trial checks passed\n";
}
