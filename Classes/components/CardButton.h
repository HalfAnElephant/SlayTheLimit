#pragma once

#include "cocos2d.h"
#include "components/BattleHud.h"
#include "core/cards/Card.h"
#include "ui/CocosGUI.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>

// 一张手牌需要按钮的触摸、禁用和点击行为，公有继承 ui::Button 使通用控件逻辑可以直接使用它。
// 牌面内容属于显示，是否有足够费用仍需战斗层判断。即使按钮暂时可点，结算前状态也可能改变。
class CardButton : public cocos2d::ui::Button {
   public:
    // static 让所有牌共用尺寸，const 禁止改写，inline 允许多个翻译单元包含这份类内定义。
    inline static const cocos2d::Size CARD_SIZE{196.0f, 282.0f};

    static CardButton* create(
        const Card& card, bool playable, std::size_t handIndex,
        const std::function<void(std::size_t, CardTypeEnum)>& onCardClicked,
        int currentCost = -999, const std::string& description = {}) {
        // 初始化成功前由局部智能指针负责释放，init 失败直接返回也不会遗失对象。
        std::unique_ptr<CardButton> button(new CardButton);
        if (!button->init()) return nullptr;
        button->ignoreContentAdaptWithSize(false);
        button->setContentSize(CARD_SIZE);
        button->setAnchorPoint({0.5f, 0.5f});
        button->playable = playable;
        button->setCascadeOpacityEnabled(true);
        button->setOpacity(playable ? 255 : 165);
        button->setPressedActionEnabled(false);
        button->drawFace(card, currentCost == -999 ? card.cost : currentCost, description);
        // Disabled cards still swallow touches so the card underneath cannot fire.
        auto owner = button.get();
        TOOLKITS::tapOrInspect(*owner, [owner, onCardClicked, handIndex, type = card.type] {
            if (!owner->playable) { sound::play(sound::EffectEnum::DENY); return; }
            if (onCardClicked) {
                sound::play(sound::EffectEnum::PAPER);
                onCardClicked(handIndex, type);
            }
        // 预览回调会晚于 create 执行。按引用捕获的 card 必须比回调活得久，const 引用本身无法保证这一点。
        }, [owner, &card, currentCost, description] {
            auto scene = owner->getScene();
            if (!scene || scene->getChildByName("cardPreview")) return;
            sound::play(sound::EffectEnum::PAPER);
            auto layer = TOOLKITS::addOverlay(*scene, 195);
            layer->setName("cardPreview");
            layer->setLocalZOrder(500);
            auto preview = CardButton::create(card, true, 0, {}, currentCost, description);
            preview->setTouchEnabled(false);
            preview->setPosition({960, 587});
            preview->setScale(2.95f);
            layer->addChild(preview);
            TOOLKITS::addLabel(*layer, "轻触任意位置收起", 36, {960, 97}, cocos2d::Color4B::WHITE, true);
            auto close = [layer] { layer->removeFromParent(); };
            layer->addClickEventListener([close](cocos2d::Ref*) { close(); });
            TOOLKITS::blockGameShortcuts(*layer);
            TOOLKITS::onEscape(*layer, close);
        });
        // 登记到自动释放池后用 release 交出所有权。若只返回 get()，局部智能指针析构时就会提前删除按钮。
        button->autorelease();
        return button.release();
    }

    bool containsCursor(const cocos2d::Vec2& cursor) const {
        return cocos2d::Rect(cocos2d::Vec2::ZERO, getContentSize())
            .containsPoint(convertToNodeSpace(cursor));
    }

    void setFocused(bool focused) {
        glow->setVisible(focused);
    }

    void setPose(const cocos2d::Vec2& position, float scale, float degrees,
                 bool animate = false) {
        constexpr int HOVER_ACTION_TAG = 1;
        stopActionByTag(HOVER_ACTION_TAG);
        if (!animate) {
            setPosition(position);
            setScale(scale);
            setRotation(degrees);
            return;
        }
        auto action = cocos2d::EaseSineOut::create(cocos2d::Spawn::create(
            cocos2d::MoveTo::create(0.16f, position),
            cocos2d::ScaleTo::create(0.16f, scale),
            cocos2d::RotateTo::create(0.16f, degrees), nullptr));
        action->setTag(HOVER_ACTION_TAG);
        runAction(action);
    }

   private:
    bool playable = false;
    cocos2d::DrawNode* glow = nullptr;

    cocos2d::Label* text(const std::string& value, float fontSize,
                          cocos2d::Vec2 position, cocos2d::Color4B color,
                          float width = 0) {
        auto label = cocos2d::Label::createWithSystemFont(value, "Arial", fontSize);
        label->setPosition(position);
        label->setTextColor(color);
        if (width > 0) {
            label->setDimensions(width, 0);
            label->setAlignment(cocos2d::TextHAlignment::CENTER);
        }
        addChild(label, 4);
        return label;
    }

    void drawFace(const Card& card, int cost, const std::string& liveDescription) {
        using namespace cocos2d;
        const Color4F accent = card.type == CardTypeEnum::ATTACK
            ? Color4F(0.81f, 0.29f, 0.18f, 1)
            : card.type == CardTypeEnum::POWER
                ? Color4F(0.47f, 0.26f, 0.67f, 1)
                : Color4F(0.03f, 0.46f, 0.47f, 1);
        auto frame=Sprite::create("ui/card.png");
        frame->setPosition(CARD_SIZE.width/2, CARD_SIZE.height/2);
        frame->setScaleX(CARD_SIZE.width/frame->getContentSize().width);
        frame->setScaleY(CARD_SIZE.height/frame->getContentSize().height);
        addChild(frame);
        const Vec2 polygon[] = {{9,1},{187,1},{195,9},{195,273},
                                {187,281},{9,281},{1,273},{1,9}};
        auto shadow=DrawNode::create();
        shadow->drawPolygon(polygon,8,Color4F(.03f,.04f,.12f,.36f),2,
                            Color4F(.01f,.02f,.08f,.46f));
        shadow->setPosition(0,-4);
        addChild(shadow,-2);
        glow = DrawNode::create();
        glow->drawPolygon(polygon,8,Color4F(0,0,0,0), 5,
                          playable ? Color4F(.45f,1,.86f,1) : Color4F(.98f,.53f,.43f,1));
        addChild(glow,-1);
        glow->setVisible(false);
        auto texture = Director::getInstance()->getTextureCache()->addImage(card.imagePath);
        if (texture) {
            // 旧立绘含印刷的费用、描述，只截取插画。横向新图直接居中裁切。
            const auto size = texture->getContentSize();
            auto crop = size.width > size.height ? Rect(Vec2::ZERO, size) :
                Rect(size.width*.087f,size.height*.157f,size.width*.826f,size.height*.394f);
            constexpr float ratio = 177.f / 112.f;
            if (crop.size.width > crop.size.height * ratio) {
                crop.origin.x += (crop.size.width - crop.size.height * ratio)/2;
                crop.size.width=crop.size.height*ratio;
            } else {
                crop.origin.y += (crop.size.height - crop.size.width/ratio)/2;
                crop.size.height=crop.size.width/ratio;
            }
            auto art = Sprite::createWithTexture(texture, crop);
            if (art) {
                art->setPosition(98, 185.f);
                art->setScaleX(177.f/art->getContentSize().width);
                art->setScaleY(112.f/art->getContentSize().height);
                addChild(art, 3);
            }
        }
        const bool unplayable=card.keywords.contains(CardKeywordEnum::UNPLAYABLE);
        BATTLE_HUD::number(*this,unplayable ? "×" : std::to_string(cost),22,{22,260},
            !playable || cost > card.cost ? Color4B(255,149,119,255) :
            cost < card.cost ? Color4B(124,255,175,255) : Color4B::WHITE);
        const bool upgraded = std::string_view(card.name).ends_with("+");
        auto title = text(card.name, 18, {113,260},
                          upgraded ? Color4B(152,255,180,255) : Color4B(255,252,221,255), 145);
        title->setDimensions(142,28);
        title->setVerticalAlignment(TextVAlignment::CENTER);
        title->setOverflow(Label::Overflow::SHRINK);
        title->enableShadow({9,23,36,255},{0,-1});
        const char* type = card.type == CardTypeEnum::ATTACK ? "攻击指令"
            : card.type == CardTypeEnum::SKILL ? "技能指令"
            : card.type == CardTypeEnum::POWER ? "持续协议"
            : card.type == CardTypeEnum::STATUS ? "异常状态" : "诅咒";
        const char* icon = card.type == CardTypeEnum::ATTACK ? "hud/battle/attack.png"
            : card.type == CardTypeEnum::SKILL ? "ui/scroll.png"
            : card.type == CardTypeEnum::POWER ? "ui/shard.png" : "hud/battle/curse.png";
        TOOLKITS::addArt(*this, icon, {65,116}, {18,18});
        text(type, 14, {109,116}, Color4B(accent));
        auto description = text(liveDescription.empty() ? describeCard(card) : liveDescription, 17, {98,60},
                                Color4B(34,42,51,255), 165);
        description->setDimensions(165, 80);
        description->setOverflow(Label::Overflow::SHRINK);
        description->setVerticalAlignment(TextVAlignment::CENTER);
    }
};
