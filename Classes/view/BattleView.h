#ifndef __BATTLE_VIEW_H__
#define __BATTLE_VIEW_H__

#include "../MySprite.h"

#include <cocos2d.h>
#include <ui/CocosGUI.h>

#include <algorithm>
#include <string>

USING_NS_CC;
using namespace cocos2d::ui;

class BattleTopBar : public cocos2d::Node {
   public:
    CREATE_FUNC(BattleTopBar);

    bool init() override {
        if (!Node::init()) {
            return false;
        }

        const float width = Director::getInstance()->getVisibleSize().width;
        const float height = 48.0f;
        setContentSize(Size(width, height));
        auto background =
            LayerColor::create(Color4B(18, 28, 42, 210), width, height);
        heartLabel = Label::createWithSystemFont("", "Arial", 20);
        moneyLabel = Label::createWithSystemFont("", "Arial", 20);
        if (!background || !heartLabel || !moneyLabel) {
            return false;
        }

        addChild(background, -1);
        const float iconSize = 30.0f;
        if (auto heartIcon = Sprite::create("hud/heart.png")) {
            heartIcon->setScale(iconSize / heartIcon->getContentSize().width);
            heartIcon->setPosition(31.0f, height / 2.0f);
            addChild(heartIcon);
        }
        if (auto moneyIcon = Sprite::create("hud/money.png")) {
            moneyIcon->setScale(iconSize / moneyIcon->getContentSize().width);
            moneyIcon->setPosition(151.0f, height / 2.0f);
            addChild(moneyIcon);
        }

        heartLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
        heartLabel->setPosition(50.0f, height / 2.0f);
        addChild(heartLabel);
        moneyLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
        moneyLabel->setPosition(170.0f, height / 2.0f);
        addChild(moneyLabel);
        return true;
    }

    void setHeart(int heart) { heartLabel->setString(std::to_string(heart)); }

    void setMoney(int money) { moneyLabel->setString(std::to_string(money)); }

   private:
    Label* heartLabel = nullptr;
    Label* moneyLabel = nullptr;
};

class BattleView {
   private:
    Node* root;
    int heart;
    int money;
    Size visibleSize;
    BattleTopBar* topBar = nullptr;
    MySprite* sprite = nullptr;
    static void problemLoading(const char* filename) {
        printf("Error while loading: %s\n", filename);
        printf(
            "Depending on how you compiled you might have to add 'Resources/' "
            "in "
            "front of filenames in HelloWorldScene.cpp\n");
    }

   public:
    BattleView(Node* rootNode,
               RoleId roleId,
               int initialHeart = 0,
               int initialMoney = 0)
        : root(rootNode), heart(initialHeart), money(initialMoney) {
        visibleSize = Director::getInstance()->getVisibleSize();

        // 显示背景图片
        const char* backgroundFile = "backgrounds/battle_background.png";
        if (auto background = Sprite::create(backgroundFile)) {
            const auto size = background->getContentSize();
            background->setScale(std::max(visibleSize.width / size.width,
                                          visibleSize.height / size.height));
            background->setPosition(
                Vec2(visibleSize.width / 2.0f, visibleSize.height / 2.0f));
            root->addChild(background, -1);
        } else {
            problemLoading(backgroundFile);
        }

        topBar = BattleTopBar::create();
        if (topBar) {
            topBar->setPosition(
                0.0f, visibleSize.height - topBar->getContentSize().height);
            topBar->setHeart(heart);
            topBar->setMoney(money);
            root->addChild(topBar, 10);
        }

        sprite = MySprite::create(roleId);
        if (sprite) {
            root->addChild(sprite, 1);
        }
    }

    void updateHeart(int newHeart) {
        heart = newHeart;
        if (topBar) {
            topBar->setHeart(heart);
        }
    }

    void updateMoney(int newMoney) {
        money = newMoney;
        if (topBar) {
            topBar->setMoney(money);
        }
    }

    auto getSprite() const { return sprite; }

    int getHeart() const { return heart; }
    int getMoney() const { return money; }
};

#endif  // __BATTLE_VIEW_H__
