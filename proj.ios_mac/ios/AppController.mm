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

#import "AppController.h"
#import "cocos2d.h"
#import "AppDelegate.h"
#import "RootViewController.h"

@implementation AppController

@synthesize window;
@synthesize viewController;

#pragma mark -
#pragma mark Application lifecycle

// Cocos2d-x 应用实例。
static AppDelegate sharedApplication;

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    
    cocos2d::Application *app = cocos2d::Application::getInstance();
    
    // 初始化 GLView 的属性。
    app->initGLContextAttrs();
    cocos2d::GLViewImpl::convertAttrs();
    
    // 可以在应用启动后执行自定义设置。

    // 把视图控制器的视图加入窗口并显示。
    window = [[UIWindow alloc] initWithFrame: [[UIScreen mainScreen] bounds]];

    // 由 RootViewController 管理 CCEAGLView。
    viewController = [[RootViewController alloc]init];
    viewController.wantsFullScreenLayout = YES;
    

    // 设置窗口的根视图控制器。
    if ( [[UIDevice currentDevice].systemVersion floatValue] < 6.0)
    {
        // 注意，addSubview 在 iOS 6 上不适用。
        [window addSubview: viewController.view];
    }
    else
    {
        // iOS 6 使用这个方法。
        [window setRootViewController:viewController];
    }

    [window makeKeyAndVisible];

    [[UIApplication sharedApplication] setStatusBarHidden:true];
    
    // 以 -NSAllowsDefaultLineBreakStrategy NO 参数启动应用可恢复旧版换行行为。
    if ( [[UIDevice currentDevice].systemVersion floatValue] >= 13.0f)
    {
        [[NSUserDefaults standardUserDefaults] setBool:NO forKey:@"NSAllowsDefaultLineBreakStrategy"];
    }
    
    // 请先创建 RootViewController，再设置 GLView。
    cocos2d::GLView *glView = cocos2d::GLViewImpl::createWithEAGLView((__bridge void *)viewController.view);
    cocos2d::Director::getInstance()->setOpenGLView(glView);
    
    // 运行 Cocos2d-x 游戏场景。
    app->run();

    return YES;
}


- (void)applicationWillResignActive:(UIApplication *)application {
    /*
     应用即将从活跃状态转为非活跃状态时调用，例如来电、收到短信或即将切到后台。
     可以在这里暂停任务、停用计时器、降低 OpenGL ES 帧率，游戏也可以在这里暂停。
     */
    // 项目已有自定义的暂停与恢复逻辑，直接调用下方方法会干扰它。
    /* cocos2d::Director::getInstance()->pause(); */
}

- (void)applicationDidBecomeActive:(UIApplication *)application {
    /*
     恢复应用处于非活跃状态时暂停或尚未启动的任务。如果应用刚从后台返回，也可以在这里刷新界面。
     */
    // 项目已有自定义的暂停与恢复逻辑，直接调用下方方法会干扰它。
    /* cocos2d::Director::getInstance()->resume(); */
}

- (void)applicationDidEnterBackground:(UIApplication *)application {
    /*
     可以在这里释放共享资源、保存数据、停用计时器，并记录恢复应用所需的状态。
     支持后台运行的应用在离开前台时会收到这个回调，可以在这里保存稍后恢复所需的状态。
     */
    cocos2d::Application::getInstance()->applicationDidEnterBackground();
}

- (void)applicationWillEnterForeground:(UIApplication *)application {
    /*
     应用从后台转为非活跃状态时调用，可在这里恢复进入后台时调整的设置。
     */
    cocos2d::Application::getInstance()->applicationWillEnterForeground();
}

- (void)applicationWillTerminate:(UIApplication *)application {
    /*
     应用即将终止时调用。
     另见 applicationDidEnterBackground:。
     */
}


#pragma mark -
#pragma mark Memory management

- (void)applicationDidReceiveMemoryWarning:(UIApplication *)application {
    /*
     清除可以重新创建或从磁盘载入的缓存对象，以释放内存。
     */
}


#if __has_feature(objc_arc)
#else
- (void)dealloc {
    [window release];
    [viewController release];
    [super dealloc];
}
#endif


@end
