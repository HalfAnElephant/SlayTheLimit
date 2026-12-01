#pragma once

#include "2d/CCSprite.h"
#include <string>

class AnimatedRoleSprite : public cocos2d::Sprite {
   public:
    enum class PlaybackModeEnum { ONCE, LOOP };

    // 优先循环播放待机动画，其次尝试静态立绘。两者均不可用时返回 nullptr。
    static AnimatedRoleSprite* create(const std::string& imageFile,
                            const std::string& animationFile,
                            float idleSpeed = 1.0f);

    // 图片或动画不存在时保留当前画面和播放状态。
    bool setImage(const std::string& filename);

    // speed 为有限正数，1.0f 是原速，2.0f 是两倍速。
    bool playAnimation(const std::string& name,
                       PlaybackModeEnum playback = PlaybackModeEnum::LOOP,
                       float speed = 1.0f);

    // 单次播完停在最后一帧，手动停止则停在当前帧。
    void stopAnimation();
    bool isAnimationPlaying();

   private:
    std::string animationPrefix;
};
