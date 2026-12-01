#pragma once

#include "MySprite.h"
#include "core/Role.h"
#include "ui/CocosGUI.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <new>
#include <string>

class BattleTopBar : public cocos2d::Node {
public:
    static BattleTopBar* create(float width, int heart) {
        std::unique_ptr<BattleTopBar> bar(new (std::nothrow) BattleTopBar);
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

    cocos2d::Label* AddStat(const char* iconFile, float x, int value) {
        const float centerY = getContentSize().height / 2.0f;
        if (auto icon = cocos2d::Sprite::create(iconFile)) {
            icon->setScale(30.0f / icon->getContentSize().width);
            icon->setPosition(x, centerY);
            addChild(icon);
        }
        auto label = cocos2d::Label::createWithSystemFont(
            std::to_string(value), "Arial", 20);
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

    static BattleView* create(const Role& role, const cocos2d::Rect& visible,
                              const HitCallback& onHit) {
        std::unique_ptr<BattleView> view(new (std::nothrow) BattleView);
        if (!view || !view->Init(role, visible, onHit)) {
            return nullptr;
        }
        view->autorelease();
        return view.release();
    }

    void ShowHit(int heart) {
        top_bar_->SetHeart(heart);
        sprite_->playAnimation(heart > 0 ? "attack" : "die",
                               MySprite::Playback::Once);
    }

private:
    bool Init(const Role& role, const cocos2d::Rect& visible,
              const HitCallback& onHit) {
        if (!Node::init()) {
            return false;
        }

        setPosition(visible.origin.x, visible.origin.y);
        setContentSize(visible.size);
        const auto [width, height] = visible.size;
        const float centerY = height / 2.0f;

        auto background = cocos2d::Sprite::create(
            "backgrounds/battle_background.png");
        if (!background) {
            return false;
        }
        const auto backgroundSize = background->getContentSize();
        background->setScale(std::max(width / backgroundSize.width,
                                      height / backgroundSize.height));
        background->setPosition(width / 2.0f, centerY);
        addChild(background, -1);

        top_bar_ = BattleTopBar::create(width, role.Hp());
        sprite_ = MySprite::create(role.SpritePath(), role.AnimationFile(), 0.5f);
        auto button = cocos2d::ui::Button::create();
        if (!top_bar_ || !sprite_ || !button) {
            return false;
        }

        top_bar_->setPosition(0.0f, height - top_bar_->getContentSize().height);
        addChild(top_bar_, 10);

        sprite_->setScale(0.5f);
        const float leftExtent = sprite_->getAnchorPointInPoints().x -
                                 sprite_->getOffsetPosition().x;
        sprite_->setPosition(16.0f + leftExtent * sprite_->getScaleX(), centerY);
        addChild(sprite_, 1);

        button->setTitleText("打她");
        button->setTitleColor(cocos2d::Color3B::WHITE);
        button->setTitleFontSize(30);
        button->setPosition(cocos2d::Vec2(width - 100.0f, centerY));
        button->addClickEventListener([this, onHit](cocos2d::Ref*) { onHit(*this); });
        addChild(button);
        return true;
    }

    BattleTopBar* top_bar_ = nullptr;
    MySprite* sprite_ = nullptr;
};
