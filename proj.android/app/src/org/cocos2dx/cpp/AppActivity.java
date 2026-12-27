/****************************************************************************
Copyright (c) 2015-2016 Chukong Technologies Inc.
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
package org.cocos2dx.cpp;

import android.os.Build;
import android.os.Bundle;
import android.view.DisplayCutout;
import android.view.KeyEvent;
import android.view.WindowInsets;
import android.window.OnBackInvokedDispatcher;

import org.cocos2dx.lib.Cocos2dxActivity;

// 继承 Cocos2dxActivity 复用引擎已经实现的窗口与渲染生命周期。重写回调时保留父类初始化，平台功能才能依托有效的 Activity 工作。
public class AppActivity extends Cocos2dxActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.setEnableVirtualButton(false);
        super.onCreate(savedInstanceState);
        if (!isTaskRoot()) return;
        setEnableAudioFocusGain(true);
        getGLSurfaceView().setMultipleTouchEnabled(false);
        getGLSurfaceView().setKeepScreenOn(true);
        mFrameLayout.setBackgroundColor(0xff101e31);
        mFrameLayout.setOnApplyWindowInsetsListener((view, insets) -> {
            fitGame(insets);
            return insets;
        });
        mFrameLayout.addOnLayoutChangeListener((view, l, t, r, b, oldL, oldT, oldR, oldB) -> {
            if (r - l != oldR - oldL || b - t != oldB - oldT) fitGame(view.getRootWindowInsets());
        });
        if (Build.VERSION.SDK_INT >= 33) {
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                OnBackInvokedDispatcher.PRIORITY_DEFAULT, () -> {
                    getGLSurfaceView().onKeyDown(KeyEvent.KEYCODE_BACK, null);
                    getGLSurfaceView().onKeyUp(KeyEvent.KEYCODE_BACK, null);
                });
        }
    }

    // 让触摸坐标与渲染表面共享安全区，旋转、分屏或系统栏变化时重新计算。
    private void fitGame(WindowInsets insets) {
        int width = mFrameLayout.getWidth(), height = mFrameLayout.getHeight();
        if (insets == null || width == 0 || height == 0) return;
        int left = insets.getSystemWindowInsetLeft(), right = insets.getSystemWindowInsetRight();
        int top = insets.getSystemWindowInsetTop(), bottom = insets.getSystemWindowInsetBottom();
        if (Build.VERSION.SDK_INT >= 28) {
            DisplayCutout cutout = insets.getDisplayCutout();
            if (cutout != null) {
                left = Math.max(left, cutout.getSafeInsetLeft());
                right = Math.max(right, cutout.getSafeInsetRight());
                top = Math.max(top, cutout.getSafeInsetTop());
                bottom = Math.max(bottom, cutout.getSafeInsetBottom());
            }
        }
        if (Build.VERSION.SDK_INT >= 29) {
            bottom = Math.max(bottom, insets.getMandatorySystemGestureInsets().bottom);
        }
        int unit = Math.min((width - left - right) / 16, (height - top - bottom) / 9);
        if (unit < 1) return;
        int x = left + (width - left - right - unit * 16) / 2;
        int y = top + (height - top - bottom - unit * 9) / 2;
        mFrameLayout.setPadding(x, y, width - x - unit * 16, height - y - unit * 9);
    }
}
