// Classes/core/BaseRole.h
// 运算层的角色基类。本文件不允许 include 任何 cocos2d 头文件。

#ifndef SLAY_THE_LIMIT_CORE_BASE_ROLE_H
#define SLAY_THE_LIMIT_CORE_BASE_ROLE_H

#include <memory>
#include <string>

// 玩家角色 0~99，敌人 100+，方便一眼看出阵营。
enum class RoleIdEnum {
    DEEP_SEEK = 0,      // DeepSeek 娘（玩家）
    GPT = 1,            // ChatGPT 娘（玩家）
    CLAUDE = 2,         // Claude 娘（玩家）
    NOISE_SWARM = 100,  // 请求噪声团（第一章普通敌人）
    TOKEN_LEECH = 101,  // Token 吸血虫（第一章普通敌人）
};

enum class AnimationTypeEnum { IDLE, ATTACK, SKILL, HURT, DIE };

// 玩家角色专用的子类，实现在后面
class BasePlayerRole;

// 敌方单位专用的子类，定义在 Enemy.h
class Enemy;

/** @brief 战斗单位（玩家角色与敌人）的抽象基类。 */
class BaseRole {
   public:
    virtual ~BaseRole() = default;

    RoleIdEnum getId() const { return id; }
    const std::string& getName() const { return name; }

    // 上限是模板数据，getHealth 是这一局的状态。
    int getMaxHealth() const { return maxHealth; }
    int getHealth() const { return health; }
    bool isAlive() const { return health > 0; }

    // 这两个会修改 health，所以不能加 const。
    void takeDamage(int amount);
    void heal(int amount);

    // 格挡：受伤时先扣格挡，扣完才扣血。回合开始时由战斗流程调用 clearBlock()。
    int getBlock() const { return block; }
    void addBlock(int amount);  // amount <= 0 时忽略
    void clearBlock() { block = 0; }

    // 敌人重写它返回 true；基类给默认实现，所以不是纯虚函数。
    virtual bool isEnemy() const { return false; }

    // 如果这是玩家角色，返回自身；否则返回 nullptr。
    // 基类默认“我不是玩家”，BasePlayerRole 把它重写成返回 this。
    virtual BasePlayerRole* asPlayer() { return nullptr; }

    // 如果这是敌人，返回自身；否则返回 nullptr。
    // 基类默认“我不是敌人”，Enemy 把它重写成返回 this。
    virtual Enemy* asEnemy() { return nullptr; }

    // 纯虚：每个具体角色必须说明自己的立绘路径。
    virtual std::string getSpritePath() const = 0;
    virtual const char* getAnimationFile() const { return ""; }

   protected:
    // 只有派生类能调用。
    BaseRole(RoleIdEnum id, std::string name, int maxHealth);

   private:
    RoleIdEnum id;
    std::string name;
    int maxHealth;
    int health;
    int block;
};

/** @brief 我方角色：在 BaseRole 之上增加“费用”这一战斗资源。
 *
 *  和 BaseRole 放在同一个头文件里，是为了让外部只 #include "core/BaseRole.h"
 *  就能同时拿到血量接口和费用接口。实现在 BasePlayerRole.cpp。
 */
class BasePlayerRole : public BaseRole {
   public:
    // 上限是模板数据，getEnergy 是这一回合的状态。
    int getMaxEnergy() const { return maxEnergy; }
    int getEnergy() const { return energy; }

    // 够不够付得起，只看不扣。
    bool canAfford(int cost) const { return cost >= 0 && energy >= cost; }

    // 成功扣除返回 true；费用不够返回 false，并且一点不扣。
    bool spendEnergy(int cost);

    // 每回合开始时恢复满。
    void resetEnergy() { energy = maxEnergy; }

    // 让基类指针能认出“我是玩家角色”，避免 dynamic_cast。
    BasePlayerRole* asPlayer() override { return this; }

   protected:
    // maxEnergy 默认 3，只有特殊角色才需要传别的值。
    BasePlayerRole(RoleIdEnum id, std::string name, int maxHealth,
                   int maxEnergy = 3);

   private:
    int maxEnergy;
    int energy;
};

std::unique_ptr<BaseRole> createRole(RoleIdEnum id);

#endif  // SLAY_THE_LIMIT_CORE_BASE_ROLE_H
