#include "view/SceneSwitch.h"

#include "components/ToolKits.h"
#include "scenes/RouteMapScene.h"
#include "components/ConfirmDialog.h"
#include "storage/SaveStore.h"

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

    //继续游戏按钮
    auto* continueButton = TOOLKITS::addButton(*scene, "继续游戏", {x, y}, size, [] {
        Director::getInstance()->replaceScene(RouteMapScene::createFromSave());
    });

    if (!SaveStore::isSaved()) {
        TOOLKITS::disableButton(continueButton);
    }

    y -= BUTTON_HEIGHT + BUTTON_GAP;
    TOOLKITS::addButton(*scene, "新游戏", {x, y}, size, [scene] {
        if(!SaveStore::isSaved()){
            Director::getInstance()->replaceScene(RouteMapScene::create());
            return;
        }
        const auto dialog = ConfirmDialog::create(*scene, "开始新游戏会覆盖当前进度，确定吗？");

        dialog.confirm->addClickEventListener([dialog](Ref*) {//确定
            dialog.overlay->removeFromParent();
            SaveStore::clear();//删数据
            Director::getInstance()->replaceScene(RouteMapScene::create());//开新局
        });
        dialog.cancel->addClickEventListener([dialog](Ref*) {//取消
            dialog.overlay->removeFromParent();
        });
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
