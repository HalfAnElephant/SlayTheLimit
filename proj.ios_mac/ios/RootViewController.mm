/****************************************************************************
 Copyright (c) 2013      cocos2d-x.org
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
// UIKit 通过控制器回调查询屏幕显示策略。把平台策略放在这里，游戏场景可以继续使用引擎的坐标与尺寸接口。

#import "RootViewController.h"
#import "cocos2d.h"
#import "platform/ios/CCEAGLView-ios.h"


@implementation RootViewController

- (void)loadView {
    self.view = [[UIView alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.view.backgroundColor = [UIColor colorWithRed:0.06 green:0.12 blue:0.19 alpha:1];
    _gameView = [CCEAGLView viewWithFrame:self.view.bounds
                             pixelFormat:(__bridge NSString *)cocos2d::GLViewImpl::_pixelFormat
                             depthFormat:cocos2d::GLViewImpl::_depthFormat
                      preserveBackbuffer:NO
                              sharegroup:nil
                           multiSampling:cocos2d::GLViewImpl::_multisamplingCount > 0
                         numberOfSamples:cocos2d::GLViewImpl::_multisamplingCount];
    _gameView.multipleTouchEnabled = NO;
    [self.view addSubview:_gameView];
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect safe = self.view.safeAreaLayoutGuide.layoutFrame;
    CGFloat unit = floor(MIN(safe.size.width / 16, safe.size.height / 9));
    if (unit < 1) return;
    _gameView.frame = CGRectMake(floor(CGRectGetMidX(safe) - 8 * unit),
                                 floor(CGRectGetMidY(safe) - 4.5 * unit), 16 * unit, 9 * unit);
    CCEAGLView *view = (CCEAGLView *)_gameView;
    cocos2d::Application::getInstance()->applicationScreenSizeChanged([view getWidth], [view getHeight]);
}

- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    return UIInterfaceOrientationMaskLandscape;
}

- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }

- (void)didReceiveMemoryWarning {
    [super didReceiveMemoryWarning];
    cocos2d::Director::getInstance()->purgeCachedData();
}

@end
