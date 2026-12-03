#include "BattleScene.h"
#include "view/BattleView.h"
#include "components/ToolKits.h"
#include "view/SceneSwitch.h"  

#include <memory>
#include <utility>

USING_NS_CC;

Scene* BattleScene::createScene() {
    return BattleScene::create();
}

Scene* BattleScene::createScene(BattleChapterEnum chapter,
                                RoleIdEnum enemyId,
                                std::function<void(bool)> onBattleFinished) {
    std::unique_ptr<BattleScene> scene(new BattleScene(chapter, enemyId));
    if (onBattleFinished) {
        scene->onBattleFinished = [callback = std::move(onBattleFinished)](
                                      bool won, int) { callback(won); };
    }
    if (!scene->init()) {
        return nullptr;
    }
    scene->autorelease();
    return scene.release();
}

/**
 * @brief 创建一个 BattleScene 场景，并初始化战斗相关参数。
 * @param chapter 当前章节的枚举值。
 * @param enemyId 敌人的角色 ID 枚举值。
 * @param deck 玩家使用的卡组。
 * @param health 玩家初始生命值。
 * @param credits 玩家初始金币数量。
 * @param onBattleFinished
 * 战斗结束后的回调函数，参数为战斗胜利与否和剩余生命值。
 * @param showMap 显示地图的回调函数，参数为当前金币数量。
 * @return 返回创建的 BattleScene 场景指针，如果初始化失败则返回 nullptr。
 */
Scene* BattleScene::createScene(BattleChapterEnum chapter,
                                RoleIdEnum enemyId,
                                const std::vector<CardIdEnum>& deck,
                                int health,
                                int credits,
                                RouteBattleResult onBattleFinished,
                                std::function<void(int)> showMap) {
    std::unique_ptr<BattleScene> scene(
        new BattleScene(chapter, enemyId, deck, health, credits));
    scene->onBattleFinished = std::move(onBattleFinished);
    scene->showMap = std::move(showMap);
    if (!scene->init()) {
        return nullptr;
    }
    scene->autorelease();
    return scene.release();
}

Scene* BattleScene::createScene(BattleChapterEnum chapter,
                                EncounterIdEnum encounter,
                                std::uint32_t seed,
                                const std::vector<CardIdEnum>& deck,
                                int health,
                                int credits,
                                RouteBattleResult onBattleFinished,
                                std::function<void(int)> showMap) {
    std::unique_ptr<BattleScene> scene(
        new BattleScene(chapter, encounter, seed, deck, health, credits));
    scene->onBattleFinished = std::move(onBattleFinished);
    scene->showMap = std::move(showMap);
    if (!scene->init()) {
        return nullptr;
    }
    scene->autorelease();
    return scene.release();
}

bool BattleScene::init() {
    if (!Scene::init()) {
        return false;
    }

    const auto visible =
        Director::getInstance()->getOpenGLView()->getVisibleRect();
    const char* backgroundFile = "backgrounds/prompt-gateway.png";
    switch (chapter) {
        case BattleChapterEnum::PROMPT_GATEWAY:
            break;
        case BattleChapterEnum::CONTEXT_ARCHIVE:
            backgroundFile = "backgrounds/context-archive.png";
            break;
        case BattleChapterEnum::COMPUTE_FURNACE:
            backgroundFile = "backgrounds/compute-furnace.png";
            break;
        case BattleChapterEnum::ROOT_KERNEL:
            backgroundFile = "backgrounds/root-kernel.png";
            break;
    }
    auto view = BattleView::create(battle, visible, backgroundFile, credits,
                                   onBattleFinished, showMap);
    if (!view) {
        return false;
    }
    addChild(view);
    TOOLKITS::addButton(*this, "返回菜单", {visible.size.width - 170, visible.size.height - 25},
                      {80, 40}, [] {
                        auto director = Director::getInstance();
                        director->popToRootScene();
                        director->replaceScene(SceneSwitch::createScene());
                      });

    return true;
}

void BattleScene::onEnter() {
    Scene::onEnter();
    TOOLKITS::fadeIn(this);
}

void BattleScene::menuCloseCallback(Ref* sender) {
    // 结束 Cocos2d-x 场景并退出应用。
    Director::getInstance()->end();

    /* 如果要返回 iOS 原生页面并保持应用运行，可以使用下方的示例触发
     * RootViewController.mm 中定义的自定义事件。 */

    // EventCustom customEndEvent("game_scene_close_event");
    // _eventDispatcher->dispatchEvent(&customEndEvent);
}
