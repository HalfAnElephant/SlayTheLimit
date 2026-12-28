#pragma once

#include "core/battle/Battle.h"
#include "save/SaveData.h"

#include <array>
#include <string_view>

class DuoGame {
public:
    enum class PhaseEnum { ROLES, FIGHT, REWARD, FINISHED };
    enum class ActionEnum : unsigned { ROLE = 1, READY, PLAY, END_TURN, REWARD };
    static constexpr std::array ROLES = {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT, RoleIdEnum::CLAUDE};
    static constexpr std::size_t MAX_STATE = 65536;
    PhaseEnum phase = PhaseEnum::ROLES;
    bool training = false;
    int stage = 0;
    int roles[2] = {0, 1};
    bool locked[2]{};
    SaveData runs[2];
    std::unique_ptr<Battle> leader;
    Battle* players[2]{};

    void start(bool practice, unsigned seed);
    static unsigned command(ActionEnum action, int index = 0, int target = 0, int choice = -1);
    bool apply(int seat, unsigned command);
    int rewardRelic(int seat) const;
    const std::string& state() const { return history; }
    bool sync(std::string_view data);

private:
    std::string history;
    unsigned seed = 0;
    void startFight();
};
