/****************************************************************************
 Copyright (c) 2010-2013 cocos2d-x.org
 Copyright (c) 2013-2016 Chukong Technologies Inc.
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
// 应用启动和窗口连接分别由系统委托接收。组织游戏视图时要保证窗口、控制器和引擎视图的生命周期彼此匹配。

#import "AppController.h"
#import "cocos2d.h"
#import "AppDelegate.h"
#import "RootViewController.h"

static AppDelegate sharedApplication;

@implementation AppController

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options {
    cocos2d::Application::getInstance()->initGLContextAttrs();
    cocos2d::GLViewImpl::convertAttrs();
    [[NSUserDefaults standardUserDefaults] setBool:NO forKey:@"NSAllowsDefaultLineBreakStrategy"];
    return YES;
}

@end

@implementation GameSceneDelegate

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
      options:(UISceneConnectionOptions *)options {
    AppController *app = (AppController *)UIApplication.sharedApplication.delegate;
    if (!app.viewController) app.viewController = [[RootViewController alloc] init];
    // CCEAGLView 在首次布局中会绘制一帧，必须先初始化渲染器。
    [app.viewController loadViewIfNeeded];
    auto director = cocos2d::Director::getInstance();
    const bool firstLaunch = !director->getOpenGLView();
    if (firstLaunch) {
        auto view = cocos2d::GLViewImpl::createWithEAGLView((__bridge void *)app.viewController.gameView);
        director->setOpenGLView(view);
    }
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = app.viewController;
    [self.window makeKeyAndVisible];
    [app.viewController.view layoutIfNeeded];

    if (firstLaunch) cocos2d::Application::getInstance()->run();
}

- (void)sceneDidEnterBackground:(UIScene *)scene {
    cocos2d::Application::getInstance()->applicationDidEnterBackground();
}

- (void)sceneWillEnterForeground:(UIScene *)scene {
    cocos2d::Application::getInstance()->applicationWillEnterForeground();
}

- (void)sceneDidDisconnect:(UIScene *)scene {
    self.window.rootViewController = nil;
    self.window = nil;
}

@end
