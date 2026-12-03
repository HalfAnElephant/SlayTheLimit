#pragma once

#include <functional>
#include <string>
#include "2d/CCSprite.h"

class HpBar;

class AnimatedRoleSprite : public cocos2d::Sprite {
   public:
    enum class PlaybackModeEnum { ONCE, LOOP, ONCE_THEN_IDLE };

    // 优先循环播放待机动画，其次尝试静态立绘。两者均不可用时返回 nullptr。
    static AnimatedRoleSprite* create(const std::string& imageFile,
                                      const std::string& animationFile,
                                      float idleSpeed = 1.0f);

    // 图片或动画不存在时保留当前画面和播放状态。
    bool setImage(const std::string& filename);

    // yBias 以精灵中心为基准，使用精灵的局部坐标。
    bool enableHpBar(int maxHealth, int currentHealth, float yBias);
    void setHpBarVisible(bool visible);
    void updateHpBar(int currentHealth);

    using cocos2d::Sprite::setTextureRect;
    void setTextureRect(const cocos2d::Rect& rect,
                        bool rotated,
                        const cocos2d::Size& untrimmedSize) override;

    /**
     * @brief 播放指定的动画。
     * @param name 动画名称。
     * @param playback 播放模式，ONCE 停在最后一帧，ONCE_THEN_IDLE
     * 播完恢复待机，LOOP 循环播放。
     * @param speed 有限正数，1.0f 是原速，2.0f 是两倍速。
     * @param onComplete 在单次动画正常播完时调用。
     */
    bool playAnimation(const std::string& name,
                       PlaybackModeEnum playback = PlaybackModeEnum::LOOP,
                       float speed = 1.0f,
                       const std::function<void()>& onComplete = {});

    // 从锚点到战斗动作最左端的距离，用来给后仰和倒地留空间。
    float getLeftExtent() const;

    // ONCE 停在最后一帧，ONCE_THEN_IDLE 播完恢复待机。
    void stopAnimation();
    bool isAnimationPlaying();

   private:
    void updateHpBarPosition();

    std::string animationPrefix;
    float idleSpeed = 1.0f;
    HpBar* hpBar = nullptr;
    float hpBarYBias = 0.0f;
};
