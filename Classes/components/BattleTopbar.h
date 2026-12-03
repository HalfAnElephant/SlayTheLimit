#pragma once

#include "BaseTopbar.h"
#include "ToolKits.h"

#include <memory>
#include <string>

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

    void setHealth(int health) {
        healthLabel->setString(std::to_string(health));
    }

    void setCredits(int credits) {
        creditsLabel->setString(std::to_string(credits));
    }

   private:
    // 保持战斗状态栏相对地图状态栏的原有尺寸比例。
    static constexpr float STAT_SCALE = 0.75f;

    bool initialize(int health, int credits) {
        if (!BaseTopbar::init()) {
            return false;
        }

        setHeight(TOOLKITS::TOPBAR_HEIGHT * STAT_SCALE);
        background = TOOLKITS::addTopbarBackground(*this);
        healthLabel =
            TOOLKITS::addTopbarStat(*this, "hud/heart.png", health, STAT_SCALE);
        creditsLabel =
            TOOLKITS::addTopbarStat(*this, "hud/money.png", credits, STAT_SCALE);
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
                                TOOLKITS::TOPBAR_STAT_GAP * STAT_SCALE}},
                     .inset = TOOLKITS::TOPBAR_INSET * STAT_SCALE},
        });
    }

    cocos2d::LayerColor* background = nullptr;
    cocos2d::Label* healthLabel = nullptr;
    cocos2d::Label* creditsLabel = nullptr;
};
