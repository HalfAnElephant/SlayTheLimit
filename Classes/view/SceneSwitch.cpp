#include "view/SceneSwitch.h"

#include "components/ToolKits.h"
#include "scenes/RouteMapScene.h"

USING_NS_CC;

cocos2d::Scene* SceneSwitch::createScene() {
    constexpr float BUTTON_WIDTH = 440.0f;
    constexpr float BUTTON_HEIGHT = 92.0f;
    constexpr float BUTTON_GAP = 28.0f;

    auto scene = cocos2d::Scene::create();
    TOOLKITS::addBackground(*scene, "backgrounds/cover.png");

    //标题
    TOOLKITS::addLabel(*scene, "Slay the Limit", 100, {360, 960},
                      TOOLKITS::TEXT_COLOR, true);

    //菜单
    const Size size(BUTTON_WIDTH, BUTTON_HEIGHT);
    const float x = 360.0f;
    float y = 760.0f;
    TOOLKITS::addButton(*scene, "继续游戏", {x, y}, size, []{});
    
    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*scene, "新游戏", {x, y}, size, [] {
        Director::getInstance()->replaceScene(RouteMapScene::create());
    });

    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*scene, "设置", {x, y}, size, []{});

    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*scene, "退出", {x, y}, size, [] {
        Director::getInstance()->end();
    });
    TOOLKITS::fadeIn(scene);
    return scene;
}
