/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.

 http://www.cocos2d-x.org

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#include "HelloWorldScene.h"
#include <iostream>
#include "MySprite.h"
#include "ui/CocosGUI.h"
#include "view/BattleView.h"

USING_NS_CC;
using namespace cocos2d::ui;

Scene* HelloWorld::createScene() {
    return HelloWorld::create();
}

// 资源文件找不到时，输出错误信息，避免因访问空指针而崩溃。
static void problemLoading(const char* filename) {
    printf("Error while loading: %s\n", filename);
    printf(
        "Depending on how you compiled you might have to add 'Resources/' in "
        "front of filenames in HelloWorldScene.cpp\n");
}

// 在 init() 中初始化这个场景实例。
bool HelloWorld::init() {
    //////////////////////////////
    // 1. 先调用基类 Scene 的 init()，初始化失败就返回 false。
    if (!Scene::init()) {
        return false;
    }

    auto visibleSize =
        Director::getInstance()->getVisibleSize();  // 获取可见区域的大小。
    Vec2 origin = Director::getInstance()
                      ->getVisibleOrigin();  // 获取可见区域的原点坐标。

    BattleView battleView(this, 100, 0);

    const char* animationFile = "characters/DeepSeek/sheets/animations.plist";
    const char* idleAnimation = "DeepSeek/idle";
    auto animations = AnimationCache::getInstance();
    if (!animations->getAnimation(idleAnimation)) {
        animations->addAnimationsWithFile(animationFile);
    }
    auto sprite = battleView.getSprite();

    if (sprite == nullptr) {
        problemLoading(animationFile);
    } else {
        sprite->playAnimation(idleAnimation, MySprite::Playback::Loop, 2.0f);
        sprite->setScale(0.5f);
        const float leftExtent =
            sprite->getAnchorPointInPoints().x - sprite->getOffsetPosition().x;
        sprite->setPosition(
            Vec2(origin.x + 16.0f + leftExtent * sprite->getScaleX(),
                 origin.y + visibleSize.height / 2));
    }

    auto button = Button::create();
    button->setTitleText("打她");
    button->setTitleColor(Color3B::WHITE);
    button->setTitleFontSize(30);
    button->setPosition(Vec2(origin.x + visibleSize.width - 100,
                             origin.y + visibleSize.height / 2));

    int hp = 100;

    button->addClickEventListener([sprite, hp, battleView](Ref*) mutable {
        if (!sprite || hp <= 0) {
            return;
        }

        hp -= 30;
        sprite->playAnimation(hp > 0 ? "DeepSeek/attack" : "DeepSeek/die",
                              MySprite::Playback::Once);
        battleView.updateHeart(hp);
    });
    this->addChild(button);
    return true;
}

void HelloWorld::menuCloseCallback(Ref* pSender) {
    // 结束 Cocos2d-x 场景并退出应用。
    Director::getInstance()->end();

    /* 如果要返回 iOS 原生页面并保持应用运行，可以使用下方的示例触发
     * RootViewController.mm 中定义的自定义事件。 */

    // EventCustom customEndEvent("game_scene_close_event");
    //_eventDispatcher->dispatchEvent(&customEndEvent);
}
