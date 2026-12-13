#pragma once
#include "core/roles/enemies/Enemy.h"

class ChapterEnemy final : public Enemy {
public:
    explicit ChapterEnemy(RoleIdEnum id);
    void rollIntent(BattleField& field, int slot) override;
    void takeTurn(BattleField& field) override;
    void onDeath(BattleField& field) override;
    void onCardPlayed(CardIdEnum card, BasePlayerRole& who) override;
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override { return animationFile.c_str(); }
    bool isMinion() const override { return getId()==RoleIdEnum::MINI_AGENT; }
    std::vector<int> getAIState() const override;
    bool restoreAIState(const std::vector<int>& state) override;
    int getPhase() const { return phase; }
    std::string describeMechanic() const override;
protected:
    void onHealthLost() override;
private:
    static constexpr int AUDIT_TURNS=7;
    static constexpr int ROOT_TURNS=5;
    const std::string animationFile;
    int phase = 1;
    int phaseTurn = 0;
    int countdown = -1;
    int previousType = -1;
    int previousCard = -1;
    int skillCount = 0;
    int repeats = 0;
};
