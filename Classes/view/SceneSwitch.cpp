#include "view/SceneSwitch.h"

#include "components/AnimatedRoleSprite.h"
#include "components/ToolKits.h"
#include "scenes/RouteMapScene.h"

#include <algorithm>


USING_NS_CC;

cocos2d::Scene* SceneSwitch::createScene() {
    constexpr float BUTTON_WIDTH = 220.0f;
    constexpr float BUTTON_HEIGHT = 46.0f;
    constexpr float BUTTON_GAP = 14.0f;

    auto scene = cocos2d::Scene::create();
    const auto visibleSize = Director::getInstance()->getVisibleSize();
    //固定画布，缩放画布大小
    auto canvas = Node::create();
    canvas->setContentSize({TOOLKITS::WIDTH, TOOLKITS::HEIGHT});
    const float scale = std::min(visibleSize.width / TOOLKITS::WIDTH, visibleSize.height / TOOLKITS::HEIGHT);
    canvas->setScale(scale);
    canvas->setPosition((visibleSize.width - TOOLKITS::WIDTH * scale) / 2, (visibleSize.height - TOOLKITS::HEIGHT * scale) / 2);
    scene->addChild(canvas);

    TOOLKITS::addBackground(*canvas, "backgrounds/cover.png");

    //标题
    TOOLKITS::addLabel(*canvas, "Slay the Limit", 50, {180, 480},TOOLKITS::TEXT_COLOR, true);

    //菜单
    const Size size(BUTTON_WIDTH, BUTTON_HEIGHT);
    const float x = 180.0f;
    float y = 380.0f;
    TOOLKITS::addButton(*canvas, "继续游戏", {x, y}, size, []{});
    
    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*canvas, "新游戏", {x, y}, size, [] {
        Director::getInstance()->replaceScene(RouteMapScene::create());
    });

    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*canvas, "设置", {x, y}, size, []{});

    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*canvas, "退出", {x, y}, size, [] {
        Director::getInstance()->end();
    });
    TOOLKITS::fadeIn(scene);
    return scene;
}
