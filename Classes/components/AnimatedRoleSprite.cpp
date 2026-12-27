#include "AnimatedRoleSprite.h"
// 从资源描述取得动画帧，再通过精灵动作播放。区分循环与单次动作，才能在攻击后交还待机动画的控制权。
#include "HpBar.h"

#include "2d/CCActionInstant.h"
#include "2d/CCActionInterval.h"
#include "2d/CCAnimation.h"
#include "2d/CCAnimationCache.h"
#include "2d/CCSpriteFrame.h"
#include "base/CCDirector.h"
#include "platform/CCFileUtils.h"
#include "renderer/CCTexture2D.h"
#include "renderer/CCTextureCache.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <new>
#include <utility>

USING_NS_CC;

constexpr int ANIMATION_ACTION_TAG = 0x4D53414E;

/**
 * @brief
 * 从动画文件中加载动画，并将动画名称加上前缀后存入 AnimationCache。
 * @param animationFile 动画文件路径。
 * @param prefix 前缀字符串，用于区分不同动画文件中的同名动画。
 * @note
 * 该函数会从指定的动画文件中读取动画数据，并将每个动画的名称加上前缀后存入全局的
 * AnimationCache 中，以便在不同动画文件中使用相同名称的动画时不会发生冲突。
 */
void loadAnimations(const std::string& animationFile,
                    const std::string& prefix) {
    auto data = FileUtils::getInstance()->getValueMapFromFile(animationFile);
    auto entry = data.find("animations");
    if (entry == data.end() || entry->second.getType() != Value::Type::MAP) {
        return;
    }
    // 全局缓存中的同名动作需要按动画文件区分。
    auto& actions = entry->second.asValueMap();
    ValueMap scopedActions;
    for (auto& [name, animation] : actions) {
        scopedActions.emplace(prefix + name, std::move(animation));
    }
    actions.swap(scopedActions);
    AnimationCache::getInstance()->addAnimationsWithDictionary(data,
                                                               animationFile);
}

AnimatedRoleSprite* AnimatedRoleSprite::create(const std::string& imageFile,
                                               const std::string& animationFile,
                                               float idleSpeed) {
    std::unique_ptr<AnimatedRoleSprite> sprite(new AnimatedRoleSprite);
    if (!sprite || !sprite->init()) {
        return nullptr;
    }

    sprite->idleSpeed = idleSpeed;
    if (!animationFile.empty()) {
        sprite->animationPrefix = animationFile + ':';
        loadAnimations(animationFile, sprite->animationPrefix);
    }
    if (!sprite->playAnimation("idle", PlaybackModeEnum::LOOP, idleSpeed) &&
        !sprite->setImage(imageFile)) {
        cocos2d::log("Could not load sprite from image '%s' or animation '%s'",
                     imageFile.c_str(), animationFile.c_str());
        return nullptr;
    }

    sprite->autorelease();
    return sprite.release();
}

bool AnimatedRoleSprite::setImage(const std::string& filename) {
    if (filename.empty()) {
        return false;
    }
    auto texture =
        Director::getInstance()->getTextureCache()->addImage(filename);
    if (!texture) {
        return false;
    }
    const auto size = texture->getContentSizeInPixels();
    auto frame = SpriteFrame::createWithTexture(texture, Rect(Vec2::ZERO, size),
                                                false, Vec2::ZERO, size);
    if (!frame) {
        return false;
    }
    stopAnimation();
    setSpriteFrame(frame);
    return true;
}

bool AnimatedRoleSprite::enableHpBar(int maxHealth, int currentHealth,
                                    float yBias) {
    auto* bar = HpBar::create(maxHealth, currentHealth);
    if (!bar) {
        return false;
    }
    if (hpBar) {
        removeChild(hpBar, true);
    }
    hpBar = bar;
    hpBarYBias = yBias;
    updateHpBarPosition();
    addChild(hpBar, 1);
    return true;
}

void AnimatedRoleSprite::setHpBarVisible(bool visible) {
    if (hpBar) {
        hpBar->setVisible(visible);
    }
}

void AnimatedRoleSprite::updateHpBar(int currentHealth) {
    if (hpBar) {
        hpBar->updateHealth(currentHealth);
    }
}

void AnimatedRoleSprite::setTextureRect(const Rect& rect,
                                        bool rotated,
                                        const Size& untrimmedSize) {
    Sprite::setTextureRect(rect, rotated, untrimmedSize);
    if (hpBar) {
        updateHpBarPosition();
    }
}

void AnimatedRoleSprite::updateHpBarPosition() {
    const auto size = getContentSize();
    hpBar->setPosition(size.width / 2.0f, size.height / 2.0f + hpBarYBias);
}

bool AnimatedRoleSprite::playAnimation(
    const std::string& name,
    PlaybackModeEnum playback,
    float speed,
    const std::function<void()>& onComplete) {
    if (animationPrefix.empty()) {
        return false;
    }
    auto animation =
        AnimationCache::getInstance()->getAnimation(animationPrefix + name);
    if (!animation || animation->getFrames().empty() || !std::isfinite(speed) ||
        speed <= 0.0f) {
        return false;
    }
    const float delayPerUnit = animation->getDelayPerUnit() / speed;
    const float duration = animation->getTotalDelayUnits() * delayPerUnit;
    if (!std::isfinite(duration) || duration <= 0.0f) {
        return false;
    }
    if (speed != 1.0f || animation->getLoops() != 1 ||
        animation->getRestoreOriginalFrame()) {
        animation = Animation::create(animation->getFrames(), delayPerUnit, 1);
        if (!animation) {
            return false;
        }
    }

    auto animate = Animate::create(animation);
    Action* action = animate;
    if (animate && playback == PlaybackModeEnum::LOOP) {
        action = RepeatForever::create(animate);
    } else if (animate &&
               (playback == PlaybackModeEnum::ONCE_THEN_IDLE || onComplete)) {
        auto finish = CallFunc::create([this, playback, onComplete] {
            if (playback == PlaybackModeEnum::ONCE_THEN_IDLE) {
                playAnimation("idle", PlaybackModeEnum::LOOP, idleSpeed);
            }
            if (onComplete) {
                onComplete();
            }
        });
        action = Sequence::createWithTwoActions(animate, finish);
    }
    if (!action) {
        return false;
    }

    stopAnimation();
    setSpriteFrame(animation->getFrames().front()->getSpriteFrame());
    action->setTag(ANIMATION_ACTION_TAG);
    runAction(action);
    CCASSERT(getActionByTag(ANIMATION_ACTION_TAG) == action,
             "Animation must be registered on this sprite");
    return true;
}

/**
 * @brief 获取从锚点到战斗动作最左端的距离。
 * @return 返回从锚点到战斗动作最左端的距离。
 */
float AnimatedRoleSprite::getLeftExtent() const {
    float extent = getAnchorPointInPoints().x - getOffsetPosition().x;
    if (animationPrefix.empty()) {
        return extent;
    }
    auto* cache = AnimationCache::getInstance();
    for (const char* name : {"idle", "attack", "skill", "hurt", "die"}) {
        auto* animation = cache->getAnimation(animationPrefix + name);
        if (!animation) {
            continue;
        }
        for (auto* pose : animation->getFrames()) {
            auto* frame = pose->getSpriteFrame();
            const float width = frame->getOriginalSize().width;
            const float anchor = width * getAnchorPoint().x;
            const float left =
                (width - frame->getRect().size.width) * 0.5f +
                frame->getOffset().x;
            extent = std::max(extent, anchor - left);
        }
    }
    return extent;
}

void AnimatedRoleSprite::stopAnimation() {
    stopActionByTag(ANIMATION_ACTION_TAG);
}

bool AnimatedRoleSprite::isAnimationPlaying() {
    return getActionByTag(ANIMATION_ACTION_TAG) != nullptr;
}
