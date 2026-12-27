#pragma once
// HUD 从战斗读取数值，向可写的父节点添加文字与图形。头文件里的 inline 函数允许多个翻译单元包含同一定义，编译器并不保证展开调用。

#include "components/ToolKits.h"
#include "core/battle/Battle.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

// 战斗中用图形传递信息。悬停才展开名字和规则解释。
namespace BATTLE_HUD {
using namespace cocos2d;

inline Label* number(Node& parent, const std::string& value, float fontSize, Vec2 position,
                     Color4B color=Color4B::WHITE) {
    auto text = Label::createWithTTF(value, "fonts/arial.ttf", fontSize);
    if (!text) text = Label::createWithSystemFont(value, "Arial", fontSize);
    text->setTextColor(color);
    text->enableOutline({17,20,38,255}, fontSize >= 32 ? 3 : 2);
    text->enableBold();
    text->setPosition(position);
    parent.addChild(text, 4);
    return text;
}

inline Sprite* icon(Node& parent, const std::string& key, Vec2 point, float size) {
    const auto path = "hud/battle/" + key + ".png";
    return TOOLKITS::addArt(parent, path.c_str(), point, {size,size});
}

inline const char* buffIcon(BuffTypeEnum type);

inline const char* intentIcon(const Intent& intent) {
    using Kind = Intent::IntentTypeEnum;
    switch (intent.getKind()) {
        case Kind::ATTACK: case Kind::ATTACK_AND_BUFF: case Kind::ATTACK_AND_DEBUFF:
        case Kind::ATTACK_AND_ADD_CARD: return "attack";
        case Kind::BUFF: return buffIcon(intent.getBuffType());
        case Kind::DEFEND: return "defend";
        case Kind::STUN: return "stun";
        case Kind::SUMMON: return "summon";
        case Kind::ADD_CARD: case Kind::ADD_CARD_AND_BUFF: return "curse";
        case Kind::PRESSURE:
            if (intent.getSlot() == 7) return "attack";
            return intent.getSlot() == 3 ? "summon" : "pressure";
        case Kind::NONE: return nullptr;
    }
    return nullptr;
}

// 图标区分当前意图和附加状态，数字显示每段伤害或施加的层数。
inline void setIntent(Node& node, const Intent& intent) {
    using Kind=Intent::IntentTypeEnum;
    node.removeAllChildren();
    const auto kind=intent.getKind();
    const auto primary = intentIcon(intent);
    if (!primary) return;
    const char* secondary = nullptr;
    if (kind == Kind::ATTACK && intent.getBlock() > 0) secondary = "defend";
    if (kind == Kind::ATTACK_AND_ADD_CARD) secondary = "curse";
    if (kind == Kind::PRESSURE && intent.getSlot() == 7) secondary = "debuff";
    const bool attack=std::string_view(primary)=="attack";
    const float offset=attack ? -27.f : 0.f;
    if (kind == Kind::BUFF || kind == Kind::DEFEND || kind == Kind::ADD_CARD) {
        icon(node, primary, {-27, 0}, 72);
        number(node, std::to_string(intent.getValue()), 42, {21, -5});
        return;
    }
    const bool addsStatus = kind == Kind::ATTACK_AND_BUFF || kind == Kind::ATTACK_AND_DEBUFF ||
                            kind == Kind::ADD_CARD_AND_BUFF;
    if (addsStatus) {
        icon(node, buffIcon(intent.getBuffType()), {-72, 7}, 55);
        number(node, std::to_string(intent.getStatusStacks()), 32, {-54, -14});
    } else if (secondary) icon(node,secondary,{offset-24,13},58);
    icon(node,primary,{offset+(secondary || addsStatus ? 9 : 0),0},76);
    if (attack) {
        auto value=std::to_string(intent.getValue());
        if (intent.getHits()>1) value+="×"+std::to_string(intent.getHits());
        auto text=number(node,value,46,{9,-8},{255,245,222,255});
        text->setAnchorPoint({0,.5f});
    }
}

inline const char* buffIcon(BuffTypeEnum type) {
    constexpr std::array names = {"vulnerable","weak","poison","strength",
        "dexterity","thorns","shrink","frail","slippery","territorial",
        "artifact","constrict","entangle","slow","crash","daze","buffer"};
    static_assert(names.size()==static_cast<std::size_t>(BuffTypeEnum::COUNT));
    return names.at(static_cast<std::size_t>(type));
}

// 单人和双人共用。文字先按实际字体换行，面板再按行高展开。
inline void showEnemyPanel(Node& panel, const Battle& battle, int index, float enemyX,
                           bool showIntent, const Battle* partner = nullptr) {
    constexpr float WIDTH = 748, HEADER = 94, MAX_BODY = 586;
    const Color4B gold(255, 221, 136, 255), mint(125, 244, 223, 255);
    const auto& foe = battle.getEnemyAt(index);
    panel.removeAllChildren();
    panel.setVisible(true);
    auto body = Node::create();
    float y = -14;
    auto line = [](Node& parent, const std::string& text, float size, Color4B color,
                   float x, float top, float width) {
        auto label = TOOLKITS::addLabel(parent, text, size, {x, top}, color);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
        label->setSystemFontName("Microsoft YaHei");
#endif
        label->setAnchorPoint({0, 1});
        label->setOverflow(Label::Overflow::RESIZE_HEIGHT);
        label->setDimensions(width, 0);
        label->enableShadow({2, 7, 19, 230}, {1, -2});
        return label->getContentSize().height;
    };
    auto row = [&](const std::string& text, const char* art, float size, Color4B color) {
        const float x = art ? 107 : 38;
        const float h = line(*body, text, size, color, x, y, WIDTH - x - 34);
        if (art) icon(*body, art, {66, y - size * .58f}, size * 1.53f);
        y -= h + 15;
    };
    if (showIntent) {
        const auto art = intentIcon(battle.previewIntent(index));
        auto action = [&](const std::string& hint, const std::string& seat) {
            const auto split = hint.find('\n');
            row(seat + hint.substr(0, split), art, 47, gold);
            if (split != std::string::npos) row(hint.substr(split + 1), nullptr, 36, Color4B::WHITE);
        };
        const auto first = battle.intentHint(index);
        const auto second = partner ? partner->intentHint(index) : first;
        if (first == second) action(first, "");
        else {
            action(first, "房主  ");
            action(second, "队友  ");
        }
    }
    const auto rule = foe.describeMechanic();
    if (!rule.empty()) row(rule, nullptr, 35, Color4B::WHITE);
    bool hasStatus = false;
    for (const auto& buff : foe.getBuffs()) {
        if (!foe.hasBuff(buff.getType())) continue;
        if (!hasStatus) {
            TOOLKITS::divider(*body, {WIDTH / 2, y - 2}, WIDTH - 76);
            y -= 17;
            row("当前状态", nullptr, 34, mint);
            hasStatus = true;
        }
        const auto& info = getBuffInfo(buff.getType());
        row(std::string(info.name) + " " + std::to_string(buff.getStacks()) +
            (info.decays ? " 回合   " : " 层   ") + Battle::buffEffect(info, buff.getStacks()),
            buffIcon(buff.getType()), 35, Color4B::WHITE);
    }
    if (!hasStatus && rule.empty() && !showIntent) row("暂无附加状态", nullptr, 36, mint);

    const float depth = -y + 12, height = HEADER + std::min(depth, MAX_BODY);
    panel.setContentSize({WIDTH, height});
    const float left = enemyX < 960 ? enemyX + 126 : enemyX - WIDTH - 126;
    panel.setPosition(std::clamp(left, 22.f, 1920 - WIDTH - 22), 986 - height);
    auto art = TOOLKITS::addBackground(panel, "backgrounds/context-archive.png");
    if (art) {
        const auto crop = panel.getContentSize() / art->getScale();
        const auto full = art->getContentSize();
        art->setTextureRect({(full.width - crop.width) / 2, (full.height - crop.height) / 2, crop.width, crop.height});
    }
    auto shade = LayerGradient::create({6, 18, 39, 249}, {14, 35, 61, 147}, {1, 0});
    shade->setContentSize(panel.getContentSize());
    panel.addChild(shade);
    auto frame = DrawNode::create();
    frame->drawRect({0, 0}, {WIDTH, height}, {1, .8f, .44f, 1});
    frame->drawRect({6, 6}, {WIDTH - 6, height - 6}, {.92f, .75f, .43f, .58f});
    frame->drawSegment({33, height - HEADER + 4}, {WIDTH - 33, height - HEADER + 4}, 1,
                       {.96f, .77f, .4f, .78f});
    for (float x : {7.f, WIDTH - 7}) {
        for (float edge : {7.f, height - 7}) {
            const Vec2 jewel[] = {{x - 10, edge}, {x, edge + 10}, {x + 10, edge}, {x, edge - 10}};
            frame->drawPolygon(jewel, 4, {.08f, .34f, .39f, 1}, 1.5f, {1, .81f, .42f, 1});
            frame->drawDot({x, edge}, 3, {.62f, 1, .93f, 1});
        }
    }
    panel.addChild(frame);
    line(panel, foe.getName() + (foe.isMinion() ? " · 召唤物" : ""), 42, Color4B::WHITE,
         37, height - 21, WIDTH - 280);
    line(panel, showIntent ? "本回合意图" : "敌人详情", 33, mint, WIDTH - 208, height - 28, 184);
    if (depth <= MAX_BODY) {
        body->setPositionY(depth);
        panel.addChild(body);
    } else {
        // 悬停时不能移开鼠标操作滚动条，超长说明自动往返滚动。
        auto clip = ui::Layout::create();
        clip->setContentSize({WIDTH, MAX_BODY});
        clip->setClippingEnabled(true);
        panel.addChild(clip);
        clip->addChild(body);
        body->setPositionY(MAX_BODY);
        const float delta = depth - MAX_BODY;
        body->runAction(RepeatForever::create(Sequence::create(DelayTime::create(2),
            MoveBy::create(delta / 70, {0, delta}), DelayTime::create(2),
            MoveBy::create(delta / 70, {0, -delta}), nullptr)));
    }
}

inline void setStates(Node& row, const BaseRole& role, float width, const Battle* battle=nullptr) {
    row.removeAllChildren();
    if (!role.isAlive()) return;
    std::vector<std::pair<std::string,int>> icons;
    if (battle) {
        if (battle->getResource()>0) {
            auto name = role.getId()==RoleIdEnum::GPT ? "tools" :
                        role.getId()==RoleIdEnum::CLAUDE ? "oath" : "insight";
            icons.emplace_back(name,battle->getResource());
        }
        if (role.getId()==RoleIdEnum::CLAUDE && battle->getClawdProgress()>0)
            icons.emplace_back("clawd",battle->getClawdProgress());
        if (!battle->getSealedPile().empty())
            icons.emplace_back("sealed",static_cast<int>(battle->getSealedPile().size()));
        for (auto id : battle->getPowers()) {
            auto name=std::string(getCard(id).imagePath);
            auto it=std::find_if(icons.begin(),icons.end(),[&](const auto& item){return item.first==name;});
            if (it==icons.end()) icons.emplace_back(name,1);
            else ++it->second;
        }
    }
    for (const auto& buff:role.getBuffs())
        if (role.hasBuff(buff.getType())) icons.emplace_back(buffIcon(buff.getType()),buff.getStacks());
    if (icons.empty()) return;
    const float step=std::min(54.f,width/static_cast<float>(icons.size()));
    const float size=std::min(44.f, step*.94f);
    for (std::size_t i=0;i<icons.size();++i) {
        const Vec2 pos((static_cast<float>(i)-(icons.size()-1)*.5f)*step,0);
        const auto& [file,count]=icons[i];
        if (file.starts_with("cards/")) TOOLKITS::addArt(row,file.c_str(),pos,{size,size});
        else icon(row,file,pos,size);
        number(row,std::to_string(count),std::min(size*.62f,23.f),pos+Vec2(size*.32f,-size*.25f));
    }
}
} // namespace BATTLE_HUD
