// UIApplicationMain 启动系统事件循环，后续初始化交由应用委托。入口不需要主动循环调用游戏帧。
#import <UIKit/UIKit.h>

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, @"AppController");
    }
}
