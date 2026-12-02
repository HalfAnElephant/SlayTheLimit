#ifndef SLAY_THE_LIMIT_BATTLE_SCENE_H
#define SLAY_THE_LIMIT_BATTLE_SCENE_H

#include "cocos2d.h"
#include "core/battle/Battle.h"

#include <functional>

using RouteBattleResult = std::function<void(bool, int)>;

enum class BattleChapterEnum {
    PROMPT_GATEWAY,   // 第一章：请求入口
    CONTEXT_ARCHIVE,  // 第二章：上下文档案库
    COMPUTE_FURNACE,  // 第三章：算力熔炉
    ROOT_KERNEL       // 第四章：根内核
};

class BattleScene : public cocos2d::Scene {
   public:
    BattleScene() = default;
    static cocos2d::Scene* createScene();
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

    BattleChapterEnum chapter = BattleChapterEnum::PROMPT_GATEWAY;
    Battle battle;
    int credits = 0;
    RouteBattleResult onBattleFinished;
    std::function<void(int)> showMap;
};

#endif  // SLAY_THE_LIMIT_BATTLE_SCENE_H
