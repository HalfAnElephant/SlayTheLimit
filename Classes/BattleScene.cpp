#include "BattleScene.h"
#include "view/BattleView.h"

USING_NS_CC;

Scene* BattleScene::createScene() {
    return BattleScene::create();
}

bool BattleScene::init() {
    if (!Scene::init()) {
        return false;
    }

    const auto visible =
        Director::getInstance()->getOpenGLView()->getVisibleRect();
    auto view = BattleView::create(battle, visible);
    if (!view) {
        return false;
    }
    addChild(view);
    return true;
}

void BattleScene::menuCloseCallback(Ref* sender) {
    // 结束 Cocos2d-x 场景并退出应用。
    Director::getInstance()->end();

    /* 如果要返回 iOS 原生页面并保持应用运行，可以使用下方的示例触发
     * RootViewController.mm 中定义的自定义事件。 */

    // EventCustom customEndEvent("game_scene_close_event");
    // _eventDispatcher->dispatchEvent(&customEndEvent);
}
