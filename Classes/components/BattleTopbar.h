#pragma once

#include "BaseTopbar.h"
#include "ToolKits.h"

#include <memory>
#include <string>

// 公有继承 BaseTopbar，战斗界面可按普通顶栏设置宽度。战斗专用控件随布局一起更新，地图无需依赖这些控件。
// 重写尺寸响应时使用 override，让编译器检查是否真的接上了基类的虚函数。
/**
 * @brief BattleTopBar 类，继承自 BaseTopbar，用于显示战斗界面的顶部状态栏。
 * 该类提供了一个静态创建方法 create()，用于创建 BattleTopBar
 * 实例，并在状态栏上显示生命值和金币数量。
 */
class BattleTopBar : public BaseTopbar {
   public:
    /**
     * @brief 创建一个 BattleTopBar 实例，并设置初始生命值和金币数量。
     * @param health 初始生命值。
     * @param credits 初始金币数量。
     * @return 返回创建的 BattleTopBar 实例。
     */
    static BattleTopBar* create(int health, int credits) {
        std::unique_ptr<BattleTopBar> bar(new BattleTopBar);
        if (!bar->initialize(health, credits)) {
            return nullptr;
        }
        bar->autorelease();
        return bar.release();
    }

    /**
     * @brief 创建一个 BattleTopBar 实例，并设置其宽度。
     * @param width 顶部状态栏的宽度。
     * @param health 初始生命值。
     * @param credits 初始金币数量。
     * @return 返回创建的 BattleTopBar 实例。
     */
    static BattleTopBar* create(float width, int health, int credits) {
        auto bar = create(health, credits);
        if (bar) {
            bar->setWidth(width);
        }
        return bar;
    }

    void setHealth(int health, int maxHealth = 0) {
        healthLabel->setString(std::to_string(health) +
            (maxHealth > 0 ? "/" + std::to_string(maxHealth) : ""));
    }

    void setCredits(int credits) {
        creditsLabel->setString(std::to_string(credits));
    }

   private:
    bool initialize(int health, int credits) {
        if (!BaseTopbar::init()) {
            return false;
        }

        setHeight(TOOLKITS::TOPBAR_HEIGHT);
        background = TOOLKITS::addTopbarBackground(*this);
        healthLabel =
            TOOLKITS::addTopbarStat(*this, "hud/heart.png", health);
        creditsLabel =
            TOOLKITS::addTopbarStat(*this, "hud/money.png", credits);
        if (!background || !healthLabel || !creditsLabel) {
            return false;
        }

        onSizeChanged();
        return true;
    }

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
        });
    }

    cocos2d::LayerColor* background = nullptr;
    cocos2d::Label* healthLabel = nullptr;
    cocos2d::Label* creditsLabel = nullptr;
};
