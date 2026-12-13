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
                                std::function<void(int)> showMap,
                                RoleIdEnum role,
                                const std::string& snapshot,
                                std::function<void(const std::string&)> onStateChanged,
                                int modules, int hotfixes,
                                std::function<void()> onHotfix) {
    std::unique_ptr<BattleScene> scene(
        new BattleScene(chapter, encounter, seed, deck, health, credits, role));
    scene->restoredSnapshot = snapshot;
    scene->onStateChanged = std::move(onStateChanged);
    scene->modules = modules;
    scene->hotfixes = hotfixes;
    scene->onHotfix = std::move(onHotfix);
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

    if (!restoredSnapshot.empty()) {
        if (!battle.restore(restoredSnapshot)) return false;
    } else {
        battle.applyModule(modules);
    }

    const char* backgroundFile = "backgrounds/arena/prompt-gateway.png";
    switch (chapter) {
        case BattleChapterEnum::PROMPT_GATEWAY:
            break;
        case BattleChapterEnum::CONTEXT_ARCHIVE:
            backgroundFile = "backgrounds/arena/context-archive.png";
            break;
        case BattleChapterEnum::COMPUTE_FURNACE:
            backgroundFile = "backgrounds/arena/compute-furnace.png";
            break;
        case BattleChapterEnum::ROOT_KERNEL:
            backgroundFile = "backgrounds/arena/root-kernel.png";
            break;
    }
    auto view = BattleView::create(battle, getContentSize(), backgroundFile,
                                   credits, onBattleFinished, showMap,
                                   onStateChanged, hotfixes, onHotfix, modules);
    if (!view) {
        return false;
    }
    addChild(view);
    view->setReturnToTitle([this] {
            auto director = Director::getInstance();
            if (!showMap) {
                director->replaceScene(SceneSwitch::createScene());
                return;
            }
            director->popToRootScene();
            director->getScheduler()->schedule(
                [director, exiting = this](float) {
                    if (director->getRunningScene() == exiting) return;
                    director->getScheduler()->unschedule("battle.returnToMenu", director);
                    director->replaceScene(SceneSwitch::createScene());
                }, director, 0, false, "battle.returnToMenu");
        });

    return true;
}

void BattleScene::onEnter() {
    Scene::onEnter();

}

void BattleScene::menuCloseCallback(Ref* sender) {
    // 结束 Cocos2d-x 场景并退出应用。
    Director::getInstance()->end();

    /* 如果要返回 iOS 原生页面并保持应用运行，可以使用下方的示例触发
     * RootViewController.mm 中定义的自定义事件。 */

    // EventCustom customEndEvent("game_scene_close_event");
    // _eventDispatcher->dispatchEvent(&customEndEvent);
}
