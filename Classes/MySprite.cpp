#include "MySprite.h"

#include "2d/CCActionInterval.h"
#include "2d/CCAnimation.h"
#include "2d/CCAnimationCache.h"
#include "2d/CCSpriteFrame.h"
#include "base/CCDirector.h"
#include "platform/CCFileUtils.h"
#include "renderer/CCTexture2D.h"
#include "renderer/CCTextureCache.h"

#include <cmath>
#include <memory>
#include <new>
#include <utility>

USING_NS_CC;

constexpr int AnimationActionTag = 0x4D53414E;

/**
 * @brief
 * 从动画文件中加载动画，并将动画名称加上前缀后存入 AnimationCache。
 * @param animationFile 动画文件路径。
 * @param prefix 前缀字符串，用于区分不同动画文件中的同名动画。
 * @note
 * 该函数会从指定的动画文件中读取动画数据，并将每个动画的名称加上前缀后存入全局的
 * AnimationCache 中，以便在不同动画文件中使用相同名称的动画时不会发生冲突。
 */
void LoadAnimations(const std::string& animationFile,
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

MySprite* MySprite::create(const std::string& imageFile,
                           const std::string& animationFile,
                           float idleSpeed) {
    std::unique_ptr<MySprite> sprite(new MySprite);
    if (!sprite || !sprite->init()) {
        return nullptr;
    }

    if (!animationFile.empty()) {
        sprite->animation_prefix_ = animationFile + ':';
        LoadAnimations(animationFile, sprite->animation_prefix_);
    }
    if (!sprite->playAnimation("idle", Playback::Loop, idleSpeed) &&
        !sprite->setImage(imageFile)) {
        cocos2d::log("Could not load sprite from image '%s' or animation '%s'",
                     imageFile.c_str(), animationFile.c_str());
        return nullptr;
    }

    sprite->autorelease();
    return sprite.release();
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
    if (animation_prefix_.empty()) {
        return false;
    }
    auto animation =
        AnimationCache::getInstance()->getAnimation(animation_prefix_ + name);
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
