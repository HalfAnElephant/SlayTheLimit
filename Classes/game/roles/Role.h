#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "game/Card.h"

enum class RoleID { DeepSeek, GPT, Claude };
enum class AnimationType { Idle, Attack, Skill, Hurt, Die };

/** @brief 定义可选角色的开局数据，并由派生类指定其精灵资源。 */
class Role {
   public:
    virtual ~Role() = default;
    std::unordered_map<AnimationType, std::string> aniPaths;

    RoleID getId() const { return id; }
    const std::string& getName() const { return name; }
    int getMaxQuota() const { return maxQuota; }
    const std::vector<Card>& getStartingDeck() const { return startingDeck; }
    virtual const char* getSpritePath() const = 0;

   protected:
    Role(RoleID id,
         std::string name,
         int maxQuota,
         std::vector<Card> startingDeck);

   private:
    RoleID id;
    std::string name;
    int maxQuota;
    std::vector<Card> startingDeck;
};

const Role& getRole(RoleID id);
