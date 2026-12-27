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

// 一次旅程要跨越多个房间，Scene 提供节点树与事件生命周期。地图拓扑和遭遇抽取交给独立规则对象，场景负责把结果显示出来。
// 查看、删除、升级都涉及选牌，用枚举区分模式可以避免多个布尔标记同时为真。只有确认具体操作后才应更新旅程数据。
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
    // 查看模式不会消费卡牌，删除和升级要走各自的确认路径。一个模式值即可明确本次选择的含义。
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
    void showBattleReward(int healed = -1);
    void chooseRelic();
    void showAcquiredRelic(int id, bool shop);
    void chapterReward();
    void showPendingGate();
    void ending();
    void finish(const std::string& title, const std::string& text, const char* art);
    void completeRoom(int openingChoice = -1);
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
    cocos2d::Node* relicBar = nullptr;
    cocos2d::Node* legend = nullptr;
    cocos2d::Node* tooltip = nullptr;
    cocos2d::Label* tooltipName = nullptr;
    cocos2d::Label* tooltipText = nullptr;
    HoverListener mouse;
    int hovered = -1;
    Kind filter = Kind::INACTIVE;
};
