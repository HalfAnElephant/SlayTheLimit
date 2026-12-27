/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.

 http://www.cocos2d-x.org

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#include "AppDelegate.h"
#include "scenes/RouteMapScene.h"
#include "view/SceneSwitch.h"
#include "view/Coop.h"
#include "scenes/BattleScene.h"
#include <cstdlib>

#include <numeric>

// #define USE_AUDIO_ENGINE 1

#if USE_AUDIO_ENGINE
#include "audio/include/AudioEngine.h"
#endif

USING_NS_CC;

static const cocos2d::Size DESIGN_RESOLUTION_SIZE = cocos2d::Size(1920, 1080);
#ifdef CC_PLATFORM_PC
static const cocos2d::Size INITIAL_WINDOW_SIZE = cocos2d::Size(1280, 720);
#endif
static const cocos2d::Size SMALL_RESOLUTION_SIZE = cocos2d::Size(480, 320);
static const cocos2d::Size MEDIUM_RESOLUTION_SIZE = cocos2d::Size(1024, 768);
static const cocos2d::Size LARGE_RESOLUTION_SIZE = cocos2d::Size(2048, 1536);

AppDelegate::AppDelegate() {}

AppDelegate::~AppDelegate() {
#if USE_AUDIO_ENGINE
    AudioEngine::end();
#endif
}

// 可以修改 glContextAttrs 来调整图形上下文的配置。
// 这些设置会影响所有平台。
void AppDelegate::initGLContextAttrs() {
    // 设置 OpenGL
    // 上下文属性，依次为红、绿、蓝、透明度、深度、模板和多重采样数。
    GLContextAttrs glContextAttrs = {8, 8, 8, 8, 24, 8, 0};

    GLView::setGLContextAttrs(glContextAttrs);
}

// 如果要用包管理器安装更多扩展包，
// 请保留此函数及其实现。
static int registerAllPackages() {
    return 0;  // 供包管理器使用的返回值。
}

bool AppDelegate::applicationDidFinishLaunching() {
    // 获取 Director，并在需要时创建游戏窗口。
    auto director = Director::getInstance();
    auto glView = director->getOpenGLView();
    if (!glView) {
#ifdef CC_PLATFORM_PC
        auto desktopView = GLViewImpl::createWithRect(
            "SlayTheLimit", cocos2d::Rect(0, 0, INITIAL_WINDOW_SIZE.width,
                                          INITIAL_WINDOW_SIZE.height),
            1.0f, true);
        if (!desktopView) {
            return false;
        }
        const int designWidth = static_cast<int>(DESIGN_RESOLUTION_SIZE.width);
        const int designHeight = static_cast<int>(DESIGN_RESOLUTION_SIZE.height);
        const int divisor = std::gcd(designWidth, designHeight);
        const int ratioWidth = designWidth / divisor;
        const int ratioHeight = designHeight / divisor;
        glfwSetWindowAspectRatio(desktopView->getWindow(), ratioWidth, ratioHeight);

        // 系统可能压缩初始窗口的某一边，按实际可用尺寸等比缩小。
        int windowWidth = 0;
        int windowHeight = 0;
        glfwGetWindowSize(desktopView->getWindow(), &windowWidth, &windowHeight);
        if (windowWidth * ratioHeight != windowHeight * ratioWidth) {
            const int units = MIN(windowWidth / ratioWidth, windowHeight / ratioHeight);
            if (units > 0) {
                desktopView->setFrameSize(units * ratioWidth, units * ratioHeight);
            }
        }
        glView = desktopView;
#else
        glView = GLViewImpl::create("SlayTheLimit");
#endif
        director->setOpenGLView(glView);
    }

    director->setDisplayStats(false);

    // 将每帧间隔设为 1/60 秒，这是默认值。
    director->setAnimationInterval(1.0f / 60);

    // 设置游戏布局使用的设计分辨率。
    glView->setDesignResolutionSize(DESIGN_RESOLUTION_SIZE.width,
                                    DESIGN_RESOLUTION_SIZE.height,
                                    ResolutionPolicy::SHOW_ALL);
    auto frameSize = glView->getFrameSize();
    // 窗口高度大于中档分辨率时，按高档尺寸计算内容缩放。
    if (frameSize.height > MEDIUM_RESOLUTION_SIZE.height) {
        director->setContentScaleFactor(
            MIN(LARGE_RESOLUTION_SIZE.height / DESIGN_RESOLUTION_SIZE.height,
                LARGE_RESOLUTION_SIZE.width / DESIGN_RESOLUTION_SIZE.width));
    }
    // 否则，窗口高度大于低档分辨率时，按中档尺寸计算内容缩放。
    else if (frameSize.height > SMALL_RESOLUTION_SIZE.height) {
        director->setContentScaleFactor(
            MIN(MEDIUM_RESOLUTION_SIZE.height / DESIGN_RESOLUTION_SIZE.height,
                MEDIUM_RESOLUTION_SIZE.width / DESIGN_RESOLUTION_SIZE.width));
    }
    // 其余情况按低档尺寸计算内容缩放。
    else {
        director->setContentScaleFactor(
            MIN(SMALL_RESOLUTION_SIZE.height / DESIGN_RESOLUTION_SIZE.height,
                SMALL_RESOLUTION_SIZE.width / DESIGN_RESOLUTION_SIZE.width));
    }

    registerAllPackages();

    // 创建首个场景。引擎通过自动释放池管理这个对象。
    auto scene = std::getenv("SLAY_COOP_TRAINING") ? BattleScene::createTraining() : SceneSwitch::createScene();
    if (!scene) {
        cocos2d::log("Could not initialize the route map");
        return false;
    }

    // 让 Director 开始运行首个场景。
    director->runWithScene(scene);
    startCoop();

    return true;
}

#ifdef CC_PLATFORM_MOBILE
void AppDelegate::applicationScreenSizeChanged(int width, int height) {
    auto view = Director::getInstance()->getOpenGLView();
    if (!view || width <= 0 || height <= 0 || view->getFrameSize().equals(Size(width, height))) return;
    view->setFrameSize(width, height);
    view->setDesignResolutionSize(DESIGN_RESOLUTION_SIZE.width, DESIGN_RESOLUTION_SIZE.height,
                                  ResolutionPolicy::SHOW_ALL);
}
#endif

// 应用进入后台时调用，例如来电使应用切到后台时。
void AppDelegate::applicationDidEnterBackground() {
    suspendLanLobby();
    Director::getInstance()->stopAnimation();

#if USE_AUDIO_ENGINE
    AudioEngine::pauseAll();
#endif
}

// 应用回到前台时调用。
void AppDelegate::applicationWillEnterForeground() {
    Director::getInstance()->startAnimation();

#if USE_AUDIO_ENGINE
    AudioEngine::resumeAll();
#endif
}
