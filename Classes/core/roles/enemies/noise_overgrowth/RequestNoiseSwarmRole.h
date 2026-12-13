// Classes/core/roles/enemies/noise_overgrowth/RequestNoiseSwarmRole.h
// 1151 请求噪声团。本文件不 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_REQUEST_NOISE_SWARM_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_REQUEST_NOISE_SWARM_ROLE_H

#include "core/roles/enemies/Enemy.h"

/** @brief 1151 请求噪声团（Request Noise Swarm）。
 *
 *  一个对象代表**一只**请求噪声团，遭遇时同时出场 3 只。
 *
 *  招式：
 *    刺击 Jab          3 伤害
 *    旋风 Whirlwind    2×3 伤害
 *    锐利凝视 Gaze     10 伤害
 *
 *  循环：首回合按站位起手——中间（slot 1）用旋风，两侧用刺击；
 *  之后「刺击」和「大动作」交替，大动作在锐利凝视/旋风里随机。
 *
 *  特性：自带滑溜 1，第一次被打时只掉 1 点血。所以打它们不要指望
 *  第一下就削掉血量，得先用小伤害把滑溜骗掉。
 */
class RequestNoiseSwarmRole final : public Enemy {
   public:
    // 额度区间 11-17，具体数值由工厂在区间内掷点决定。
    static constexpr int MIN_MAX_HEALTH = 11;
    static constexpr int MAX_MAX_HEALTH = 17;
    static constexpr int JAB_DAMAGE = 3;          // 刺击
    static constexpr int WHIRLWIND_DAMAGE = 2;    // 旋风每段
    static constexpr int WHIRLWIND_HITS = 3;      // 旋风段数
    static constexpr int GAZE_DAMAGE = 10;        // 锐利凝视
    static constexpr int SLIPPERY_STACKS = 1;     // 自带的滑溜层数

    explicit RequestNoiseSwarmRole(int maxHealth = MIN_MAX_HEALTH);

    void rollIntent(BattleField& field, int slot) override;

    std::string getSpritePath() const override;
    const char* getAnimationFile() const override;

    std::vector<int> getAIState() const override { return {static_cast<int>(nextIsBig)}; }
    bool restoreAIState(const std::vector<int>& state) override {
        if (state.size() != 1 || state[0] < 0 || state[0] > 1) return false;
        nextIsBig = static_cast<bool>(state[0]);
        return true;
    }

   private:
    // 大动作：锐利凝视 / 旋风 等概率二选一。
    void useBigMove(BattleField& field);

    // 下一手是不是大动作。首回合按站位决定初值，
    // 之后每回合翻转，形成「刺击 ↔ 大动作」的交替。
    bool nextIsBig = false;
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_ENEMIES_NOISE_OVERGROWTH_REQUEST_NOISE_SWARM_ROLE_H
