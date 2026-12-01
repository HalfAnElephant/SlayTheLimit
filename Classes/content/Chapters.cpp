#include "Content.h"

const std::array<BattleNode, 2>& getTrialRoute() {
    static const std::array<BattleNode, 2> nodes{{
        {u8"第一场 · 请求噪声团", 12, {{BreakDown, Review, IronBasin}}},
        {u8"第二场 · 请求噪声团", 12, {{IronBasin, BreakDown, Review}}}
    }};
    return nodes;
}
