#pragma once

#include "2d/CCSprite.h"

#include <string>

// 直接使用 Sprite 的位置、缩放、旋转、翻转、透明度和场景节点接口。
class MySprite : public cocos2d::Sprite {
   public:
    enum class Playback { Once, Loop };

    static MySprite* create(const std::string& filename = {});
    static MySprite* createWithAnimation(const std::string& name,
                                         Playback playback = Playback::Loop,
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
};
