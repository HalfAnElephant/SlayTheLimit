#pragma once

#include "2d/CCNode.h"
#include "base/CCEventDispatcher.h"
#include "base/CCEventListenerMouse.h"
#include "base/CCEventMouse.h"

#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
#include "base/CCDirector.h"
#include "platform/desktop/CCGLViewImpl-desktop.h"
#endif

#include <functional>
#include <optional>

// 作为被监听节点的成员使用，每个节点注册一次。
class HoverListener {
   public:
    void attach(
        cocos2d::Node& node,
        const std::function<void(std::optional<cocos2d::Vec2>)>& onChange) {
        auto mouse = cocos2d::EventListenerMouse::create();
        const auto updateCursor = [this, onChange](cocos2d::EventMouse* event) {
            // 桌面事件已将光标转换为游戏世界坐标。
            cursor = cocos2d::Vec2(event->getCursorX(), event->getCursorY());
            onChange(cursor);
        };
        mouse->onMouseUp = updateCursor;
        mouse->onMouseMove = [updateCursor](cocos2d::EventMouse* event) {
            using MouseButton = cocos2d::EventMouse::MouseButton;
            if (event->getMouseButton() == MouseButton::BUTTON_UNSET) {
                updateCursor(event);
            }
        };
        node.getEventDispatcher()->addEventListenerWithSceneGraphPriority(
            mouse, &node);
#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
        // 鼠标离窗和窗口失焦不会产生可依赖的移动事件。
        node.schedule(
            [this, onChange](float) {
                if (!cursor) {
                    return;
                }
                auto view = static_cast<cocos2d::GLViewImpl*>(
                    cocos2d::Director::getInstance()->getOpenGLView());
                auto window = view->getWindow();
                if (!glfwGetWindowAttrib(window, GLFW_HOVERED) ||
                    !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
                    reset();
                    onChange(cursor);
                }
            },
            "HoverListener.window");
#endif
    }

    std::optional<cocos2d::Vec2> getCursor() const { return cursor; }

    void reset() { cursor.reset(); }

   private:
    std::optional<cocos2d::Vec2> cursor;
};
