#pragma once

#include <functional>

namespace cocos2d { class Scene; }

void showOpening(cocos2d::Scene& scene, const std::function<void()>& read);
