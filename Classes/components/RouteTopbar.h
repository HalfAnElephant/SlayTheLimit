#pragma once

#include "BaseTopbar.h"
#include "ToolKits.h"

#include <functional>
#include <memory>
#include <string>

// 地图与战斗共享跟随父节点宽度的行为，公有继承使地图栏也可作为 Node 添加。具体内容由地图栏组合，基类只处理通用布局。
// 尺寸变化由基类触发，调用方更新内容时无需知道每组节点如何对齐。
/**
 * @brief RouteTopbar 类，继承自 BaseTopbar，用于显示路线图界面的顶部状态栏。
 */
class RouteTopbar : public BaseTopbar {
   public:
    /**
     * @brief 创建一个 RouteTopbar
     * 实例，并设置初始生命值、金币数量、旅程标题以及按钮的回调函数。
     * @param health 初始生命值。
     * @param credits 初始金币数量。
     * @param journeyTitle 旅程按钮的标题。
     * @param focusAction 定位当前按钮的回调函数。
     * @param journeyAction 旅程按钮的回调函数。
     * @return 返回创建的 RouteTopbar 实例。
     */
    static RouteTopbar* create(int health,
                               int credits,
                               const char* journeyTitle,
                               const std::function<void()>& focusAction,
                               const std::function<void()>& journeyAction) {
        std::unique_ptr<RouteTopbar> bar(new RouteTopbar);
        if (!bar->initialize(health, credits, journeyTitle, focusAction,
                             journeyAction)) {
            return nullptr;
        }
        bar->autorelease();
        return bar.release();
    }

    void addAction(int index, const char* icon, const std::string& hint,
                   const std::function<void()>& click) {
        const float x = 33.f + 103.f * index;
        auto button = TOOLKITS::iconButton(*actions, icon, {x, 34}, 60, click);
        auto tip = TOOLKITS::addPanel(*actions, {std::min(x, 265.f), -50}, {254, 78});
        TOOLKITS::addLabel(*tip, hint, 25, {127, 39}, TOOLKITS::TEXT_COLOR, true);
        tip->setVisible(false);
        TOOLKITS::hover(*button, [tip, button] {
            tip->setVisible(true);
            button->setScale(1.12f);
        }, [tip, button] {
            tip->setVisible(false);
            button->setScale(1);
        });
    }

    void setHealth(int health) {
        healthLabel->setString(std::to_string(health));
    }

    void setHealth(int health, int maxHealth) {
        healthLabel->setString(std::to_string(health) + "/" +
                               std::to_string(maxHealth));
    }

    void setCredits(int credits) {
        creditsLabel->setString(std::to_string(credits));
    }

    void setChapter(int number, const char* title) {
        chapterLabel->setString("第 " + std::to_string(number) + " 章  /  " +
                                title);
        onSizeChanged();
    }

   private:
    /**
     * @brief 初始化 RouteTopbar
     * 实例，并设置初始生命值、金币数量、旅程标题以及按钮的回调函数。
     * @param health 初始生命值。
     * @param credits 初始金币数量。
     * @param journeyTitle 旅程按钮的标题。
     * @param focusAction 定位当前按钮的回调函数。
     * @param journeyAction 旅程按钮的回调函数。
     */
    bool initialize(int health,
                    int credits,
                    const char* journeyTitle,
                    const std::function<void()>& focusAction,
                    const std::function<void()>& journeyAction) {
        if (!BaseTopbar::init()) {
            return false;
        }

        setHeight(TOOLKITS::TOPBAR_HEIGHT);
        background = TOOLKITS::addTopbarBackground(*this);
        healthLabel = TOOLKITS::addTopbarStat(*this, "hud/heart.png", health);
        creditsLabel = TOOLKITS::addTopbarStat(*this, "hud/money.png", credits);
        chapterLabel = TOOLKITS::addLabel(*this, "", 34, {}, {255,242,194,255});
        actions = cocos2d::Node::create();
        if (!background || !healthLabel || !creditsLabel || !chapterLabel ||
            !actions) {
            return false;
        }

        actions->setContentSize({375, 68});
        addChild(actions);
        addAction(0, "ui/compass.png", "定位当前 [Home]", focusAction);
        addAction(3, std::string(journeyTitle) == "返回战斗" ? "hud/battle/attack.png" : "ui/home.png",
                  journeyTitle, journeyAction);

        onSizeChanged();
        return true;
    }

    /**
     * @brief 当 RouteTopbar 的大小发生变化时，调整背景和子节点的布局。
     * 该方法会在每次渲染前被调用，以确保 RouteTopbar
     * 在父节点尺寸发生变化时，能够及时调整自身的宽度和子节点的布局。
     */
    void onSizeChanged() override {
        if (!background) {
            return;
        }

        background->setContentSize(getContentSize());
        layoutItems({
            .left = {.items = {{*healthLabel->getParent()},
                               {*creditsLabel->getParent(),
                                TOOLKITS::TOPBAR_STAT_GAP + 6}},
                     .inset = TOOLKITS::TOPBAR_INSET},
            .center = {.items = {{*chapterLabel}}},
            .right = {.items = {{*actions}}, .inset = TOOLKITS::TOPBAR_INSET},
        });
    }

    cocos2d::LayerColor* background = nullptr;
    cocos2d::Label* healthLabel = nullptr;
    cocos2d::Label* creditsLabel = nullptr;
    cocos2d::Label* chapterLabel = nullptr;
    cocos2d::Node* actions = nullptr;
};
