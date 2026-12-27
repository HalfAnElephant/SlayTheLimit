#pragma once
// 片头通过独立入口接入场景，调用方无需管理解码缓存。具体播放类留在实现文件内，减少界面对媒体细节的依赖。

#include <functional>

namespace cocos2d { class Scene; }

void showOpening(cocos2d::Scene& scene, const std::function<void()>& read);
