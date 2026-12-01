#ifndef __ROLE_SPRITE_H__
#define __ROLE_SPRITE_H__

#include "Role.h"
#include "cocos2d.h"

class RoleSprite : public cocos2d::Sprite {
   private:
    const Role& role;

   public:
    explicit RoleSprite(const Role& role);

    void playAnimation(AnimationType type, bool loop = false);
};

#endif  // __ROLE_SPRITE_H__