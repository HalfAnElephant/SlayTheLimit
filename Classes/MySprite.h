#pragma once

#include "2d/CCSprite.h"
#include "core/Role.h"

#include <string>

/**
 * @brief
 * MySprite 是对 cocos2d::Sprite
 * 的扩展，提供了更方便的接口来创建和管理精灵对象。
 * @details
 * MySprite 提供了从图片文件创建精灵、播放动画以及控制动画播放状态的功能。
 * 你可以使用 setImage 方法设置精灵的图片，使用 playAnimation
 * 方法播放动画，并使用 stopAnimation 方法停止动画。
 * @note
 * MySprite 依赖于 cocos2d-x
 * 的动画系统，因此在使用动画功能之前，需要确保已经正确加载了动画资源。
 */
class MySprite : public cocos2d::Sprite {
   public:
    RoleId roleId;
    Role* role = nullptr;
    enum class Playback { Once, Loop };

    static MySprite* create(RoleId roleId);
    static MySprite* createWithAnimation(const std::string& name,
                                         Playback playback,
                                         RoleId roleId,
                                         float speed = 1.0f);

    // 图片或动画不存在时保留当前画面和播放状态。
    bool setImage(const std::string& filename);

    // 用 AnimationCache::addAnimationsWithFile
    // 加载动画及其引用的图集后，按名称播放。
    // speed 为有限正数，1.0f 是原速，2.0f 是两倍速。
    bool playAnimation(const std::string& name,
                       Playback playback = Playback::Loop,
                       float speed = 1.0f);

    // 单次播完停在最后一帧，手动停止则停在当前帧。
    void stopAnimation();
    bool isAnimationPlaying();
    auto getRole() const { return role; }
};
