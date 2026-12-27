#pragma once

#include "components/BattleHud.h"

#include <memory>
#include <string>

// 血条由多个可视部分组成，继承 Node 后能统一移动和挂接。它接收显示值，实际扣血仍由角色规则处理。
// 把显示更新和扣血分开，可以按动画进度逐次改变血条，同时保留战斗已经算出的最终结果。
class HpBar : public cocos2d::Node {
   public:
    static HpBar* create(int maxHealth, int currentHealth) {
        if (maxHealth<=0 || currentHealth<0 || currentHealth>maxHealth) return nullptr;
        std::unique_ptr<HpBar> bar(new HpBar);
        if (!bar->init()) return nullptr;
        bar->maxHealth=maxHealth;
        bar->setContentSize({WIDTH,28});
        bar->setAnchorPoint({.5f,.5f});
        bar->track=cocos2d::DrawNode::create();
        bar->addChild(bar->track);
        bar->healthLabel=BATTLE_HUD::number(*bar,"",24,{WIDTH/2,15});
        bar->shield=cocos2d::Node::create();
        bar->shield->setPosition({-5,14});
        bar->addChild(bar->shield,5);
        BATTLE_HUD::icon(*bar->shield,"guard",{},62);
        bar->shieldLabel=BATTLE_HUD::number(*bar->shield,"",26,{0,1});
        bar->updateHealth(currentHealth);
        bar->autorelease();
        return bar.release();
    }

    bool updateHealth(int health, int block=0) {
        using namespace cocos2d;
        if (health<0 || health>maxHealth) return false;
        healthLabel->setString(std::to_string(health)+"/"+std::to_string(maxHealth));
        shield->setVisible(block>0);
        shieldLabel->setString(std::to_string(block));
        track->clear();
        const Vec2 start(10,14), end(WIDTH-10,14);
        track->drawSegment(start,end,17,Color4F(.05f,.08f,.12f,.88f));
        if (block>0) track->drawSegment(start,end,15,Color4F(.35f,.89f,1,1));
        track->drawSegment(start,end,12,Color4F(.19f,.12f,.16f,1));
        if (health>0) {
            const auto filled=start+(end-start)*(static_cast<float>(health)/maxHealth);
            track->drawSegment(start,filled,11,Color4F(.81f,.15f,.19f,1));
            track->drawSegment(start+Vec2(0,5),filled+Vec2(0,5),4,Color4F(1,.37f,.28f,.89f));
        }
        return true;
    }

   private:
    static constexpr float WIDTH=246;
    int maxHealth=0;
    cocos2d::DrawNode* track=nullptr;
    cocos2d::Label* healthLabel=nullptr;
    cocos2d::Node* shield=nullptr;
    cocos2d::Label* shieldLabel=nullptr;
};
