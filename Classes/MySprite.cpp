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
#include <new>
#include <utility>

USING_NS_CC;

namespace {
constexpr int AnimationActionTag = 0x4D53414E;
}

MySprite* MySprite::create(const RoleId roleId) {
    std::unique_ptr<MySprite> sprite(new (std::nothrow) MySprite);

    auto filename = CreateRole(roleId)->SpritePath();

    if (sprite && sprite->init() &&
        (filename.empty() || sprite->setImage(filename))) {
        sprite->roleId = roleId;
        sprite->role = CreateRole(roleId).release();

        const std::string animationFile = sprite->role->AnimationFile();
        const auto cachePrefix = animationFile + ':';
        auto animations = AnimationCache::getInstance();

        if (!animationFile.empty() &&
            !animations->getAnimation(cachePrefix + "idle")) {
            auto data =
                FileUtils::getInstance()->getValueMapFromFile(animationFile);
            if (auto entry = data.find("animations"); entry != data.end()) {
                // 全局缓存中的同名动作需要按动画文件区分。
                auto& actions = entry->second.asValueMap();
                ValueMap scopedActions;
                for (auto& [name, animation] : actions) {
                    scopedActions.emplace(cachePrefix + name,
                                          std::move(animation));
                }
                actions.swap(scopedActions);
                animations->addAnimationsWithDictionary(data, animationFile);
            }
        }

        sprite->autorelease();
        return sprite.release();
    }
    return nullptr;
}
static MySprite* createWithAnimation(const std::string& name,
                                     MySprite::Playback playback,
                                     RoleId roleId,
                                     float speed = 1.0f) {
    auto sprite = MySprite::create(roleId);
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
    if (!role) {
        return false;
    }
    const auto cacheKey = std::string(role->AnimationFile()) + ':' + name;
    auto animation = AnimationCache::getInstance()->getAnimation(cacheKey);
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
