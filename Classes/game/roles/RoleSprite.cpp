#include "RoleSprite.h"

RoleSprite::RoleSprite(const Role& role) : role(role) {
    const auto* path = role.getSpritePath();
    if (!path) {
        throw std::invalid_argument("Role sprite path is null");
    }
    if (!initWithFile(path)) {
        throw std::runtime_error("Failed to load role sprite from file: " +
                                 std::string(path));
    }
}

/**
 * @brief 播放角色的指定动画
 * @param type 动画类型
 * @param loop 是否循环播放, 默认为 false
 */
void RoleSprite::playAnimation(AnimationType type, bool loop = false) {
    const auto it = role.aniPaths.find(type);
    if (it == role.aniPaths.end()) {
        throw std::invalid_argument("Animation type not found for role");
    }
    const auto& path = it->second;
    if (path.empty()) {
        throw std::invalid_argument("Animation path is empty for role");
    }

    auto animation = cocos2d::Animation::create();
    animation->addSpriteFrameWithFile(path);
    animation->setDelayPerUnit(0.1f);    // 设置每帧的延迟时间
    animation->setLoops(loop ? -1 : 1);  // 设置循环次数，-1表示无限循环

    auto animate = cocos2d::Animate::create(animation);
    runAction(animate);
}