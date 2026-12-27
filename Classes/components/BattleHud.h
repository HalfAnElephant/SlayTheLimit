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

// 图标区分当前意图和附加状态，数字显示每段伤害或施加的层数。
inline void setIntent(Node& node, const Intent& intent) {
    using Kind=Intent::IntentTypeEnum;
    node.removeAllChildren();
    const auto kind=intent.getKind();
    const char* primary = nullptr;
    const char* secondary = nullptr;
    switch (kind) {
        case Kind::ATTACK:
            primary="attack";
            if (intent.getBlock()>0) secondary="defend";
            break;
        case Kind::ATTACK_AND_BUFF: primary="attack"; secondary="buff"; break;
        case Kind::ATTACK_AND_DEBUFF: primary="attack"; secondary="debuff"; break;
        case Kind::ATTACK_AND_ADD_CARD: primary="attack"; secondary="curse"; break;
        case Kind::DEFEND: primary="defend"; break;
        case Kind::BUFF: primary=buffIcon(intent.getBuffType()); break;
        case Kind::ADD_CARD: primary="curse"; break;
        case Kind::ADD_CARD_AND_BUFF: primary="curse"; secondary="buff"; break;
        case Kind::SUMMON: primary="summon"; break;
        case Kind::STUN: primary="stun"; break;
        case Kind::PRESSURE:
            if (intent.getSlot()==7) { primary="attack"; secondary="debuff"; }
            else primary = intent.getSlot()==3 ? "summon" : "pressure";
            break;
        case Kind::NONE: return;
    }
    const bool attack=std::string_view(primary)=="attack";
    const float offset=attack ? -27.f : 0.f;
    if (kind == Kind::BUFF || kind == Kind::DEFEND || kind == Kind::ADD_CARD) {
        icon(node, primary, {-27, 0}, 72);
        number(node, std::to_string(intent.getValue()), 34, {21, -5});
        return;
    }
    if (kind == Kind::ATTACK_AND_BUFF || kind == Kind::ATTACK_AND_DEBUFF || kind == Kind::ADD_CARD_AND_BUFF) {
        icon(node, buffIcon(intent.getBuffType()), {-72, 7}, 55);
        number(node, std::to_string(intent.getStatusStacks()), 24, {-54, -14});
    } else if (secondary) icon(node,secondary,{offset-24,13},58);
    icon(node,primary,{offset+(secondary?9:0),0},76);
    if (attack) {
        auto value=std::to_string(intent.getValue());
        if (intent.getHits()>1) value+="×"+std::to_string(intent.getHits());
        auto text=number(node,value,38,{9,-8},{255,245,222,255});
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
