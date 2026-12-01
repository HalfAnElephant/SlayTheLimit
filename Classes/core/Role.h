// Classes/core/Role.h
// 运算层的角色基类。本文件不允许 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_ROLE_H_
#define SLAY_THE_LIMIT_CORE_ROLE_H_

#include <memory>
#include <string>

// 玩家角色 0~99，敌人 100+，方便一眼看出阵营。
enum class RoleId {
    kDeepSeek = 0,      // DeepSeek 娘（玩家）
    kGPT = 1,           // ChatGPT 娘（玩家）
    kClaude = 2,        // Claude 娘（玩家）
    kNoiseSwarm = 100,  // 请求噪声团（第一章普通敌人）
    kTokenLeech = 101,  // Token 吸血虫（第一章普通敌人）
};

enum class AniType { idle, attack, skill, hurt, die };

// 玩家角色专用的子类，实现在后面
class PlayerRole;

// 敌方单位专用的子类，实现在后面
class Enemy;

/** @brief 战斗单位（玩家角色与敌人）的抽象基类。 */
class Role {
   public:
    virtual ~Role() = default;

    RoleId Id() const { return id_; }
    const std::string& Name() const { return name_; }

    // 上限是模板数据，Hp 是这一局的状态。
    int MaxHp() const { return max_hp_; }
    int Hp() const { return hp_; }
    bool IsAlive() const { return hp_ > 0; }

    // 这两个会修改 hp_，所以不能加 const。
    void TakeDamage(int amount);
    void Heal(int amount);

    // 格挡：受伤时先扣格挡，扣完才扣血。回合开始时由战斗流程调用 ClearBlock()。
    int Block() const { return block_; }
    void AddBlock(int amount);  // amount <= 0 时忽略
    void ClearBlock() { block_ = 0; }

    // 敌人重写它返回 true；基类给默认实现，所以不是纯虚函数。
    virtual bool IsEnemy() const { return false; }

    // 如果这是玩家角色，返回自身；否则返回 nullptr。
    // 基类默认“我不是玩家”，PlayerRole 把它重写成返回 this。
    virtual PlayerRole* AsPlayer() { return nullptr; }

    // 如果这是敌人，返回自身；否则返回 nullptr。
    // 基类默认“我不是敌人”，Enemy 把它重写成返回 this。
    virtual Enemy* AsEnemy() { return nullptr; }

    // 纯虚：每个具体角色必须说明自己的立绘路径。
    virtual std::string SpritePath() const = 0;
    virtual const char* AnimationFile() const { return ""; }

   protected:
    // 只有派生类能调用。
    Role(RoleId id, std::string name, int max_hp);

   private:
    RoleId id_;
    std::string name_;
    int max_hp_;
    int hp_;
    int block_;
};

/** @brief 我方角色：在 Role 之上增加“费用”这一战斗资源。
 *
 *  和 Role 放在同一个头文件里，是为了让外部只 #include "core/Role.h"
 *  就能同时拿到血量接口和费用接口。实现在 PlayerRole.cpp。
 */
class PlayerRole : public Role {
   public:
    // 上限是模板数据，Energy 是这一回合的状态。
    int MaxEnergy() const { return max_energy_; }
    int Energy() const { return energy_; }

    // 够不够付得起，只看不扣。
    bool CanAfford(int cost) const { return cost >= 0 && energy_ >= cost; }

    // 成功扣除返回 true；费用不够返回 false，并且一点不扣。
    bool SpendEnergy(int cost);

    // 每回合开始时恢复满。
    void ResetEnergy() { energy_ = max_energy_; }

    // 让基类指针能认出“我是玩家角色”，避免 dynamic_cast。
    PlayerRole* AsPlayer() override { return this; }

   protected:
    // max_energy 默认 3，只有特殊角色才需要传别的值。
    PlayerRole(RoleId id, std::string name, int max_hp, int max_energy = 3);

   private:
    int max_energy_;
    int energy_;
};

/** @brief 敌方单位：在 Role 之上增加“站位”和“回合计数”。
 *
 *  和 PlayerRole 一样放在这个头文件里，外部只 #include "core/Role.h"
 *  就能拿到全部角色接口。实现在 Enemy.cpp。
 */
class Enemy : public Role {
   public:
    // 所有敌人都是敌人，派生类不用再各自重写一遍。
    bool IsEnemy() const override { return true; }

    // 让基类指针能认出“我是敌人”，对应 PlayerRole 的 AsPlayer()。
    Enemy* AsEnemy() override { return this; }

    // 站位：0 表示最左边，战斗流程按站位从左到右依次行动。
    int Slot() const { return slot_; }
    void SetSlot(int slot) { slot_ = slot; }

    // 已经行动过的回合数，多阶段敌人用它判断第几回合该做什么。
    int TurnCount() const { return turn_; }

    // TODO: 意图（Intent）暂未实现，等战斗流程接入后再补。

   protected:
    Enemy(RoleId id, std::string name, int max_hp, int slot);

   private:
    int slot_;  // 站位序号：0 表示最左边，数字越大越靠右
    int turn_;  // 已经行动过的回合数：从 0 开始，每行动一次加 1
};

std::unique_ptr<Role> CreateRole(RoleId id);

#endif  // SLAY_THE_LIMIT_CORE_ROLE_H_
