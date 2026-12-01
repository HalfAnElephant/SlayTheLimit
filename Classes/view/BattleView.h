#pragma once

#include "MySprite.h"
#include "core/BaseRole.h"
#include "ui/CocosGUI.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <new>
#include <string>

class BattleTopBar : public cocos2d::Node {
   public:
    /**
     * 用于创建一个 BattleTopBar 实例。
     * @param width 顶部栏的宽度。
     * @param heart 生命数量。
     */
    static BattleTopBar* create(float width, int heart) {
        std::unique_ptr<BattleTopBar> bar(new BattleTopBar);
        if (!bar || !bar->Init(width, heart)) {
            return nullptr;
        }
        bar->autorelease();
        return bar.release();
    }

    void SetHeart(int heart) { heart_label_->setString(std::to_string(heart)); }

   private:
    bool Init(float width, int heart) {
        if (!Node::init()) {
            return false;
        }

        constexpr float height = 48.0f;
        setContentSize(cocos2d::Size(width, height));
        auto background = cocos2d::LayerColor::create(
            cocos2d::Color4B(18, 28, 42, 210), width, height);
        if (!background) {
            return false;
        }
        addChild(background, -1);

        heart_label_ = AddStat("hud/heart.png", 31.0f, heart);
        return heart_label_ && AddStat("hud/money.png", 151.0f, 0);
    }

    /**
     * 添加一个状态图标和对应的数值标签。
     * @param iconFile 图标文件路径。
     * @param x 图标和标签的水平位置。
     * @param value 初始数值。
     * @return 返回创建的数值标签。
     */
    cocos2d::Label* AddStat(const char* iconFile, float x, int value) {
        const float centerY = getContentSize().height / 2.0f;
        if (auto icon = cocos2d::Sprite::create(iconFile)) {
            icon->setScale(30.0f / icon->getContentSize().width);
            icon->setPosition(x, centerY);
            addChild(icon);
        }
        auto label = cocos2d::Label::createWithSystemFont(std::to_string(value),
                                                          "Arial", 20);
        if (label) {
            label->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
            label->setPosition(x + 19.0f, centerY);
            addChild(label);
        }
        return label;
    }

    cocos2d::Label* heart_label_ = nullptr;
};

class BattleView : public cocos2d::Node {
   public:
    using HitCallback = std::function<void(BattleView&)>;

    static BattleView* create(const BaseRole& role,
                              const cocos2d::Rect& visible,
                              const HitCallback& onHit) {
        std::unique_ptr<BattleView> view(new BattleView);
        if (!view || !view->Init(role, visible, onHit)) {
            return nullptr;
        }
        view->autorelease();
        return view.release();
    }

    /**
     * 显示角色受到攻击的动画效果，并更新生命值。
     * @param heart 更新后的生命值。
     */
    void ShowHit(int heart) {
        top_bar_->SetHeart(heart);
        sprite_->playAnimation(heart > 0 ? "attack" : "die",
                               MySprite::Playback::Once);
    }

   private:
    /**
     * @brief 初始化 BattleView 实例。
     * @param role 角色对象，用于获取角色的属性和状态。
     * @param visible 可见区域的矩形，用于设置 BattleView 的位置和大小。
     * @param onHit 当角色受到攻击时的回调函数。
     * @return 如果初始化成功，返回 true；否则返回 false。
     */
    bool Init(const BaseRole& role,
              const cocos2d::Rect& visible,
              const HitCallback& onHit) {
        if (!Node::init()) {
            return false;
        }

        setPosition(visible.origin.x, visible.origin.y);
        setContentSize(visible.size);
        const auto [width, height] = visible.size;
        const float centerY = height / 2.0f;

        // 添加背景
        auto background =
            cocos2d::Sprite::create("backgrounds/battle_background.png");
        if (!background) {
            return false;
        }
        const auto backgroundSize = background->getContentSize();
        background->setScale(std::max(width / backgroundSize.width,
                                      height / backgroundSize.height));
        background->setPosition(width / 2.0f, centerY);
        addChild(background, -1);

        // 添加 top_bar
        top_bar_ = BattleTopBar::create(width, role.getHealth());
        sprite_ =
            MySprite::create(role.getSpritePath(), role.getAnimationFile(), 0.5f);
        auto button = cocos2d::ui::Button::create();
        if (!top_bar_ || !sprite_ || !button) {
            return false;
        }
        top_bar_->setPosition(0.0f, height - top_bar_->getContentSize().height);
        addChild(top_bar_, 10);

        // 管理角色
        sprite_->setScale(0.5f);
        const float leftExtent = sprite_->getAnchorPointInPoints().x -
                                 sprite_->getOffsetPosition().x;
        sprite_->setPosition(16.0f + leftExtent * sprite_->getScaleX(),
                             centerY);
        addChild(sprite_, 1);

        button->setTitleText("打她");
        button->setTitleColor(cocos2d::Color3B::WHITE);
        button->setTitleFontSize(30);
        button->setPosition(cocos2d::Vec2(width - 100.0f, centerY));
        button->addClickEventListener(
            [this, onHit](cocos2d::Ref*) { onHit(*this); });
        addChild(button);
        return true;
    }

    BattleTopBar* top_bar_ = nullptr;
    MySprite* sprite_ = nullptr;
};
