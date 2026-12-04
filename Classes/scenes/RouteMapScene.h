#pragma once

#include "cocos2d.h"
#include "core/cards/Card.h"
#include "core/route/EncounterDirector.h"
#include "core/route/RouteMap.h"
#include "save/SaveData.h"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace cocos2d::ui {
class Button;
class ScrollView;
}  // namespace cocos2d::ui

class RouteTopbar;

/**
 * @brief RouteMapScene 类，继承自 cocos2d::Scene，用于显示游戏的路线地图。
 * 该类提供了一个静态创建方法 create()，用于创建 RouteMapScene
 * 实例，并在场景中显示路线地图、房间信息和相关操作按钮。
 */
class RouteMapScene : public cocos2d::Scene {
   public:
    CREATE_FUNC(RouteMapScene);
    bool init() override;
    void onEnter() override;

    //@brief 从存档恢复。
    static cocos2d::Scene* createFromSave();


   private:
    using RoomOption = std::pair<std::string, std::function<void()>>;

    void startRun();
    void loadChapter();
    void buildMap();
    void openBattleMap(int currentHealth) const;
    void paintMap();
    void focusCurrentFloor(bool animated);
    bool canEnter(int row, int lane) const;
    void enterRoom(int row, int lane);
    void openBattle(int row, int lane, RoomKindEnum kind);
    void openEvent(int row, int lane);
    void completeRoom(int row, int lane);
    void showRoom(const char* title,
                  const char* description,
                  const char* art,
                  std::vector<RoomOption> options);
    void saveGame();
    //@brief 从存档数据恢复状态。返回 false 表示数据不合法
    bool restoreFromSave(const SaveData& data);
    //@brief 显示战斗奖励弹窗。只负责显示，credits 由调用方先发放。
    void showBattleReward(int row, int lane, int reward);

    std::uint32_t seed = 0;
    std::mt19937 random;
    RouteMap map{0, 0};

    /** @brief 一局一套出怪调度。
     *
     *  用 optional 是因为它没有默认构造：必须等 startRun() 摇出种子才能建。
     *  整局只建一次，种子固定；换章只调用 startChapter()，不重新播种。
     */
    std::optional<EncounterDirector> director;

    UnknownRoomRoller unknownRooms;
    int chapter = 0;
    int maxHealth = 0;
    int health = 0;
    int credits = 0;
    int pendingFloor = -1;
    int pendingLane = -1;
    bool preview = false;
    bool finished = false;
    bool lost = false;
    std::vector<CardIdEnum> deck;
    std::vector<int> route;
    std::vector<int> seenEvents;
    std::vector<std::array<cocos2d::ui::Button*, RouteMap::LANES>> roomButtons;
    std::vector<std::array<RoomKindEnum, RouteMap::LANES>> revealedRooms;
    cocos2d::Node* modal = nullptr;
    cocos2d::ui::ScrollView* scroll = nullptr;
    cocos2d::DrawNode* lines = nullptr;
    RouteTopbar* topbar = nullptr;
    cocos2d::Label* progress = nullptr;
    SavePositionEnum position = SavePositionEnum::MAP;
    bool pendingRewardResume = false;//加载存档后要补弹一个'待领取的奖励'弹窗"
    
};
