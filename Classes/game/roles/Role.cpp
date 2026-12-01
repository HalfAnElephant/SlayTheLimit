#include "Role.h"

#include <stdexcept>
#include <utility>

#include "RoleDeepSeek.h"

Role::Role(RoleID id,
           std::string name,
           int maxQuota,
           std::vector<Card> startingDeck)
    : id(id),
      name(std::move(name)),
      maxQuota(maxQuota),
      startingDeck(std::move(startingDeck)) {}

const Role& getRole(RoleID id) {
    switch (id) {
        case RoleID::DeepSeek: {
            static const RoleDeepSeek role;
            return role;
        }
        default:
            throw std::invalid_argument("Role is unavailable in the trial");
    }
}
