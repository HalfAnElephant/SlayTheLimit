#pragma once

#include "cocos2d.h"
#include "components/HoverListener.h"
#include "save/SaveData.h"

#include <array>
#include <functional>
#include <optional>

namespace cocos2d::ui {
class Button;
class ScrollView;
}
class RouteTopbar;

class RouteMapScene : public cocos2d::Scene {
   public:
    CREATE_FUNC(RouteMapScene);
    static cocos2d::Scene* createRun(const SaveData& data, bool preview = false);
    static cocos2d::Scene* createFromSave();
    bool init() override;
    void onEnter() override;

   private:
    using RoomOption = std::pair<std::string, std::function<void()>>;
    using Kind = RoomKindEnum;
    enum class DeckActionEnum { VIEW, REMOVE, UPGRADE };

    void buildMap();
    void paintMap();
    void updateHover(std::optional<cocos2d::Vec2> cursor);
    void focusCurrentFloor(bool animated);
    void focusNode(int id, bool animated);
    int current() const;
    Kind displayed(int id) const;
    void enterRoom(int id);
    void showPending();
    void openBattle();
    void openEvent();
    void openShop();
    void openDeck(DeckActionEnum action, int page = 0);
    void openRest();
    void showBattleReward();
    void chooseRelic();
    void chapterReward();
    void showPendingGate();
    void ending();
    void finish(const std::string& title, const std::string& text, const char* art);
    void completeRoom();
    cocos2d::Node* openModal(const std::string& title, const std::string& description,
                             float width = 1720, const char* icon = nullptr);
    void closeModal();
    void showRoom(const std::string& title, const std::string& description,
                  const char* art, std::vector<RoomOption> options);
    void showChapterIntro();
    void showStory(const std::string& title, const char* art,
                   std::vector<std::string> beats, std::function<void()> done, int page = 0);
    void saveGame();

    SaveData run;
    RouteMap map{0, 0};
    bool preview = false;
    bool finished = false;
    bool resume = false;
    std::vector<cocos2d::ui::Button*> roomButtons;
    cocos2d::Node* modal = nullptr;
    cocos2d::ui::ScrollView* scroll = nullptr;
    cocos2d::DrawNode* lines = nullptr;
    RouteTopbar* topbar = nullptr;
    cocos2d::Label* progress = nullptr;
    std::array<cocos2d::Label*, 3> inventory{};
    cocos2d::Node* legend = nullptr;
    cocos2d::Node* tooltip = nullptr;
    cocos2d::Label* tooltipName = nullptr;
    cocos2d::Label* tooltipText = nullptr;
    HoverListener mouse;
    int hovered = -1;
    Kind filter = Kind::INACTIVE;
};
