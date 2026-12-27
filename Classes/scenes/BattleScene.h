#ifndef SLAY_THE_LIMIT_BATTLE_SCENE_H
#define SLAY_THE_LIMIT_BATTLE_SCENE_H

#include "cocos2d.h"
#include "core/battle/Battle.h"

#include <functional>

using RouteBattleResult = std::function<void(bool, int)>;

// 章节描述场景环境，敌人编号描述参战对象。类型不同可防止工厂参数错位。
enum class BattleChapterEnum {
    PROMPT_GATEWAY,   // 第一章：请求入口
    CONTEXT_ARCHIVE,  // 第二章：上下文档案库
    COMPUTE_FURNACE,  // 第三章：算力熔炉
    ROOT_KERNEL       // 第四章：根内核
};

// 战斗是可独立进入和退出的一屏，公有派生 Scene，便于交给引擎切换。场景组装规则对象和视图，规则层不依赖场景。
// createScene 的重载分别接受单个敌人或整场遭遇。牌组按 const 引用输入，场景不能通过它改地图的牌组，也不能据此假设引用永久有效。
// RouteBattleResult 把胜负与数值带回调用方。回调隔开了战斗和地图，训练入口可以选择不同的后续流程。
class BattleScene : public cocos2d::Scene {
   public:
    BattleScene() = default;
    static cocos2d::Scene* createScene();
    static cocos2d::Scene* createTraining();
    static cocos2d::Scene* createScene(
        BattleChapterEnum chapter,
        RoleIdEnum enemyId,
        std::function<void(bool)> onBattleFinished = {});
    static cocos2d::Scene* createScene(BattleChapterEnum chapter,
                                       RoleIdEnum enemyId,
                                       const std::vector<CardIdEnum>& deck,
                                       int health,
                                       int credits,
                                       RouteBattleResult onBattleFinished,
                                       std::function<void(int)> showMap);

    /** @brief 按遭遇开一场战斗。
     *
     *  正式流程走这个重载：遭遇和种子都由地图层的 EncounterDirector 决定，
     *  BattleScene 只负责把它们转交给 Battle。
     *
     *  @param encounter 本场要打的遭遇（编队和站位写在遭遇表里）。
     *  @param seed      本场战斗的随机种子，控制敌人血量掷点。
     */
    static cocos2d::Scene* createScene(BattleChapterEnum chapter,
                                       EncounterIdEnum encounter,
                                       std::uint32_t seed,
                                       const std::vector<CardIdEnum>& deck,
                                       int health,
                                       int credits,
                                       RouteBattleResult onBattleFinished,
                                       std::function<void(int)> showMap,
                                       RoleIdEnum role = RoleIdEnum::CLAUDE,
                                       const std::string& snapshot = {},
                                       std::function<void(const std::string&)> onStateChanged = {},
                                       int modules = 0, int hotfixes = 0,
                                       std::function<void()> onHotfix = {}, RelicBag relics = {});

    bool init() override;
    void onEnter() override;

    // 点击关闭菜单项时调用的回调函数。
    void menuCloseCallback(cocos2d::Ref* sender);

    // 此宏生成静态 create() 方法，用于创建并初始化场景。
    CREATE_FUNC(BattleScene);

   private:
    BattleScene(BattleChapterEnum chapter, RoleIdEnum enemyId)
        : chapter(chapter), battle(enemyId) {}

    BattleScene(BattleChapterEnum chapter,
                RoleIdEnum enemyId,
                const std::vector<CardIdEnum>& deck,
                int health,
                int credits)
        : chapter(chapter), battle(enemyId, deck, health), credits(credits) {}

    BattleScene(BattleChapterEnum chapter,
                EncounterIdEnum encounter,
                std::uint32_t seed,
                const std::vector<CardIdEnum>& deck,
                int health,
                int credits,
                RoleIdEnum role, RelicBag relics)
        : chapter(chapter),
          battle(encounter, deck, health, seed, role, relics),
          credits(credits) {}

    BattleChapterEnum chapter = BattleChapterEnum::PROMPT_GATEWAY;
    Battle battle;
    bool training = false;
    int credits = 0;
    RouteBattleResult onBattleFinished;
    std::function<void(int)> showMap;
    std::function<void(const std::string&)> onStateChanged;
    std::function<void()> onHotfix;
    std::string restoredSnapshot;
    int modules = 0;
    int hotfixes = 0;
};

#endif  // SLAY_THE_LIMIT_BATTLE_SCENE_H
