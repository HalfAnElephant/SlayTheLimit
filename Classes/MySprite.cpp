#include "MySprite.h"

#include "2d/CCActionInterval.h"
#include "2d/CCAnimation.h"
#include "2d/CCAnimationCache.h"
#include "2d/CCSpriteFrame.h"
#include "base/CCDirector.h"
#include "renderer/CCTexture2D.h"
#include "renderer/CCTextureCache.h"

#include <cmath>
#include <new>

USING_NS_CC;

namespace {
constexpr int AnimationActionTag = 0x4D53414E;
}

MySprite* MySprite::create(const std::string& filename) {
    auto sprite = new (std::nothrow) MySprite;
    if (sprite && sprite->init() &&
        (filename.empty() || sprite->setImage(filename))) {
        sprite->autorelease();
        return sprite;
    }
    delete sprite;
    return nullptr;
}

MySprite* MySprite::createWithAnimation(const std::string& name,
                                        Playback playback,
                                        float speed) {
    auto sprite = create();
    return sprite && sprite->playAnimation(name, playback, speed) ? sprite
                                                                  : nullptr;
}

bool MySprite::setImage(const std::string& filename) {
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

bool MySprite::playAnimation(const std::string& name,
                             Playback playback,
                             float speed) {
    auto animation = AnimationCache::getInstance()->getAnimation(name);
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
    }

    auto animate = Animate::create(animation);
    Action* action = animate;
    if (animate && playback == Playback::Loop) {
        action = RepeatForever::create(animate);
    }
    if (!action) {
        return false;
    }

    stopAnimation();
    setSpriteFrame(animation->getFrames().front()->getSpriteFrame());
    action->setTag(AnimationActionTag);
    runAction(action);
    CCASSERT(getActionByTag(AnimationActionTag) == action,
             "Animation must be registered on this sprite");
    return true;
}

void MySprite::stopAnimation() {
    stopActionByTag(AnimationActionTag);
}

bool MySprite::isAnimationPlaying() {
    return getActionByTag(AnimationActionTag) != nullptr;
}
