#include "RunState.h"

RunState::RunState(RoleID roleId)
    : role(&::getRole(roleId)),
      currentQuota(role->getMaxQuota()),
      keepCard(role->getStartingDeck()) {}

RoleID RunState::getRoleId() const {
    return role->getId();
}

int RunState::getCurrentQuota() const {
    return currentQuota;
}

int RunState::getMaxQuota() const {
    return role->getMaxQuota();
}

const std::vector<Card>& RunState::getKeepCard() const {
    return keepCard;
}

const BattleNode* RunState::getNode() const {
    const auto& route = getTrialRoute();
    return nodeIndex < route.size() ? &route[nodeIndex] : nullptr;
}

bool RunState::submitVictory(std::size_t node, BattleOutcome outcome, int remainingQuota) {
    const auto* current = getNode();
    if (!current || node != nodeIndex || rewardPending || outcome != BattleOutcome::Victory
        || remainingQuota <= 0 || remainingQuota > getMaxQuota()) {
        return false;
    }
    currentQuota = remainingQuota;
    credits += current->credits;
    rewardPending = true;
    return true;
}

bool RunState::finishReward(int choice) {
    if (!rewardPending || choice < -1) {
        return false;
    }
    const auto& rewards = getNode()->rewards;
    if (choice >= static_cast<int>(rewards.size())) {
        return false;
    }
    if (choice >= 0) {
        keepCard.emplace_back(rewards[choice]);
    }
    rewardPending = false;
    ++nodeIndex;
    return true;
}
