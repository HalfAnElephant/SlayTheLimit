#pragma once

#include "cocos2d.h"
#include "core/cards/Card.h"
#include "core/route/RouteMap.h"

#include <array>
#include <functional>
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

    std::uint32_t seed = 0;
    std::mt19937 random;
    RouteMap map{0, 0};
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
    cocos2d::Node* canvas = nullptr;
    cocos2d::Node* modal = nullptr;
    cocos2d::ui::ScrollView* scroll = nullptr;
    cocos2d::DrawNode* lines = nullptr;
    RouteTopbar* topbar = nullptr;
    cocos2d::Label* progress = nullptr;
};
