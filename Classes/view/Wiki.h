#pragma once

#include "core/Relic.h"
#include "cocos2d.h"

namespace wiki {
void open(cocos2d::Node& parent, RelicBag bag = {}, bool inventory = false);
const char* relicIcon(int id);
void fillRelicBar(cocos2d::Node& bar, RelicBag bag, int turn = 0);
bool showIntent();
void addIntentToggle(cocos2d::Node& parent, cocos2d::Vec2 position);
}
