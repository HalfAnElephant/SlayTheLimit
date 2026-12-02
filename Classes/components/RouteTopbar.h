#pragma once

#include "BaseTopbar.h"
#include "ToolKits.h"

#include <functional>
#include <memory>
#include <string>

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
        chapterLabel = TOOLKITS::addLabel(*this, "", 24, {});
        actions = cocos2d::Node::create();
        if (!background || !healthLabel || !creditsLabel || !chapterLabel ||
            !actions) {
            return false;
        }

        constexpr float BUTTON_WIDTH = 102.0f;
        constexpr float BUTTON_HEIGHT = 34.0f;
        constexpr float BUTTON_GAP = 19.0f;
        const cocos2d::Size buttonSize(BUTTON_WIDTH, BUTTON_HEIGHT);
        // 按钮和各自的边框一起随右侧按钮组移动。
        actions->setContentSize({2 * BUTTON_WIDTH + BUTTON_GAP, BUTTON_HEIGHT});
        addChild(actions);
        if (!TOOLKITS::addButton(*actions, "定位当前",
                                 {BUTTON_WIDTH / 2, BUTTON_HEIGHT / 2},
                                 buttonSize, focusAction) ||
            !TOOLKITS::addButton(
                *actions, journeyTitle,
                {BUTTON_WIDTH * 1.5f + BUTTON_GAP, BUTTON_HEIGHT / 2},
                buttonSize, journeyAction)) {
            return false;
        }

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
                                TOOLKITS::TOPBAR_STAT_GAP}},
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
