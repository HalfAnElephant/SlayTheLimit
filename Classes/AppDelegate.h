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

#ifndef SLAY_THE_LIMIT_APP_DELEGATE_H
#define SLAY_THE_LIMIT_APP_DELEGATE_H

#include "cocos2d.h"

/**
@brief Cocos2d-x 应用的启动与生命周期回调。

这里使用私有继承，对 Director 隐藏基类的部分接口。
*/
class AppDelegate : private cocos2d::Application {
   public:
    AppDelegate();
    virtual ~AppDelegate();

    void initGLContextAttrs() override;
#ifdef CC_PLATFORM_MOBILE
    void applicationScreenSizeChanged(int width, int height) override;
#endif

    /**
    @brief 在这里初始化 Director 并创建首个场景。
    @return true 表示初始化成功，应用继续运行。
    @return false 表示初始化失败，应用退出。
    */
    bool applicationDidFinishLaunching() override;

    /**
    @brief 应用进入后台时调用。
    此处会停止场景动画。
    */
    void applicationDidEnterBackground() override;

    /**
    @brief 应用即将回到前台时调用。
    此处会恢复场景动画。
    */
    void applicationWillEnterForeground() override;
};

#endif  // SLAY_THE_LIMIT_APP_DELEGATE_H
