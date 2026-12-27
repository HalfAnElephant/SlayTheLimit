#include "BattleScene.h"
// 场景工厂把不同入口的参数转换成一场战斗。检查续局时要同时关注遭遇种子和已发生的操作，单靠种子只能复现相同的起点。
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

Scene* BattleScene::createTraining() {
    std::unique_ptr<BattleScene> scene(new BattleScene(
        BattleChapterEnum::PROMPT_GATEWAY, RoleIdEnum::CACHE_SLIME_S,
        Battle::createStarterDeck(RoleIdEnum::CLAUDE), 72, 0));
    // 训练只持有临时战斗，不连接地图、存档或奖励回调。
    scene->training = true;
    auto owner = scene.get();
    scene->onBattleFinished = [owner](bool won, int) {
        auto overlay = TOOLKITS::addOverlay(*owner);
        TOOLKITS::addPanel(*overlay, {960, 540}, {1000, 480});
        TOOLKITS::addHeading(*overlay, won ? "实战训练完成" : "再试一次也没关系", {960, 706});
        TOOLKITS::addLabel(*overlay, "训练不会改变旅程或存档，可以随时再次练习。", 30,
                          {960, 564}, TOOLKITS::TEXT_COLOR, true);
        TOOLKITS::addButton(*overlay, "再练一次", {720, 420}, {360, 80}, [] {
            if (auto next = BattleScene::createTraining())
                Director::getInstance()->replaceScene(next);
        });
        TOOLKITS::addButton(*overlay, "返回标题", {1200, 420}, {360, 80}, [] {
            Director::getInstance()->replaceScene(SceneSwitch::createScene());
        }, 30, TOOLKITS::ButtonStyleEnum::BACK);
    };
    if (!scene->init()) return nullptr;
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
                                std::function<void()> onHotfix, RelicBag relics) {
    std::unique_ptr<BattleScene> scene(
        new BattleScene(chapter, encounter, seed, deck, health, credits, role, relics));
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
    CCASSERT(!training || (!onStateChanged && !showMap && !onHotfix && restoredSnapshot.empty()),
             "Training must never connect to run persistence");
    auto view = BattleView::create(battle, getContentSize(), backgroundFile,
                                   credits, onBattleFinished, showMap,
                                   onStateChanged, hotfixes, onHotfix, modules);
    if (!view) {
        return false;
    }
    addChild(view);
    if (training) {
        view->setTraining(true);
        auto guide = TOOLKITS::addPanel(*view, {1075, 1044}, {760, 64});
        guide->setLocalZOrder(20);
        auto text = TOOLKITS::addLabel(*guide, "", 28, {380, 32}, TOOLKITS::TEXT_COLOR, true);
        text->setDimensions(715, 52);
        text->setOverflow(Label::Overflow::SHRINK);
        text->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
        auto updateGuide = [this, text](float) {
            if (battle.isOver()) {
                text->setString("训练结束    /    点右侧查看结果，可再次练习");
            } else if (battle.getTurn() > 1) {
                text->setString("03    自由练习    /    观察敌人意图，击败对手");
            } else if (battle.getCardsPlayedTotal() > 0) {
                text->setString("02    规划防御    /    缓存优先抵消伤害，点右侧结束回合");
            } else {
                text->setString("01    试着出牌    /    长按看牌，选中攻击牌后点敌人");
            }
        };
        updateGuide(0);
        schedule(updateGuide, .2f, "training.guide");
        auto exit = TOOLKITS::addButton(*view, "退出训练", {1575, 1044}, {210, 58}, [] {
            Director::getInstance()->replaceScene(SceneSwitch::createScene());
        }, 25, TOOLKITS::ButtonStyleEnum::BACK);
        exit->setLocalZOrder(21);
    }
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
    sound::playMusic(chapter == BattleChapterEnum::ROOT_KERNEL ?
                     sound::MusicEnum::TOWER : sound::MusicEnum::BATTLE);
}

void BattleScene::menuCloseCallback(Ref* sender) {
    // 结束 Cocos2d-x 场景并退出应用。
    Director::getInstance()->end();

    /* 如果要返回 iOS 原生页面并保持应用运行，可以使用下方的示例触发
     * RootViewController.mm 中定义的自定义事件。 */

    // EventCustom customEndEvent("game_scene_close_event");
    // _eventDispatcher->dispatchEvent(&customEndEvent);
}
