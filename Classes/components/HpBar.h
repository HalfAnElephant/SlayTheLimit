#pragma once

#include "components/ToolKits.h"

#include <memory>
#include <string>

class HpBar : public cocos2d::Node {
   public:
    static HpBar* create(int maxHealth, int currentHealth) {
        std::unique_ptr<HpBar> hpBar(new HpBar);
        if (maxHealth <= 0 || !hpBar->init()) {
            return nullptr;
        }
        hpBar->maxHealth = maxHealth;
        hpBar->healthBar = cocos2d::ui::LoadingBar::create("ui/hp_bar.png");
        if (!hpBar->healthBar) {
            return nullptr;
        }
        const auto size = hpBar->healthBar->getContentSize();
        const cocos2d::Vec2 center(size.width / 2.0f, size.height / 2.0f);
        hpBar->setContentSize(size);
        hpBar->setAnchorPoint({0.5f, 0.5f});
        if (!TOOLKITS::addBackground(*hpBar,
                                     cocos2d::Color4B(10, 14, 20, 190))) {
            return nullptr;
        }
        hpBar->healthBar->setPosition(center);
        hpBar->addChild(hpBar->healthBar);
        hpBar->healthLabel = TOOLKITS::addLabel(*hpBar, "", 14, center,
                                                cocos2d::Color4B::WHITE, true);
        hpBar->healthLabel->enableShadow();
        if (!hpBar->updateHealth(currentHealth)) {
            return nullptr;
        }
        hpBar->autorelease();
        return hpBar.release();
    }

    bool updateHealth(int currentHealth) {
        if (currentHealth < 0 || currentHealth > maxHealth) {
            return false;
        }
        healthLabel->setString(std::to_string(currentHealth) + " / " +
                               std::to_string(maxHealth));
        healthBar->setPercent(100.0f * currentHealth / maxHealth);
        return true;
    }

   private:
    HpBar() = default;

    int maxHealth = 0;
    cocos2d::Label* healthLabel = nullptr;
    cocos2d::ui::LoadingBar* healthBar = nullptr;
};
