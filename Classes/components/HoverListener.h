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
#include <utility>

// 悬停是可附加给不同节点的行为，用组合让已有按钮和普通节点都能使用。记录上一次命中才能区分进入、移动和离开。
// getCursor 末尾的 const 保证查询不改监听器，按值返回 optional 可表示暂无位置。捕获 this 的事件回调不能晚于监听器寿命。
/**
 * @brief HoverListener 类用于监听鼠标悬浮事件。
 * @details HoverListener 提供了 attachHover
 * 方法，可以将悬浮监听附加到指定的节点上，并在鼠标进入、离开和移动时触发相应的回调函数。它还提供了
 * attach 方法，可以将原始光标监听附加到节点上，供需要自行命中的控件使用。
 * @note HoverListener 仅在桌面平台（Windows、Mac、Linux）上有效。
 */
class HoverListener {
   public:
    // 把进入、离开、移动分别绑定。std::function 能容纳捕获场景状态的闭包，按值复制闭包不会延长其内部裸指针指向对象的寿命。
    class Callbacks {
       public:
        std::function<void(cocos2d::Vec2)> onEnter;
        std::function<void()> onLeave;
        std::function<void(cocos2d::Vec2)> onMove;
    };

    /**
     * @brief 将悬浮监听附加到指定的节点上。
     * @param node 要附加悬浮监听的节点。
     * @param callbacks 悬浮事件的回调函数，包括鼠标进入、离开和移动时的回调。
     * @note 当鼠标进入节点范围时，会触发 onEnter
     * 回调；当鼠标离开节点范围时，会触发 onLeave
     * 回调；当鼠标在节点范围内移动时，会触发 onMove 回调
     */
    void attachHover(cocos2d::Node& node, Callbacks callbacks) {
        attach(node, [&node, callbacks = std::move(callbacks),
                      lastHit = std::optional<cocos2d::Vec2>{}](
                         auto position) mutable {
            bool inside =
                position &&
                cocos2d::Rect(cocos2d::Vec2::ZERO, node.getContentSize())
                    .containsPoint(node.convertToNodeSpace(*position));
            for (auto* parent = &node; inside && parent;
                 parent = parent->getParent()) {
                inside = parent->isVisible();
            }
            const auto previous = lastHit;
            lastHit = inside ? position : std::nullopt;
            if (!previous && lastHit) {
                if (callbacks.onEnter)
                    callbacks.onEnter(*position);
            } else if (previous && !lastHit) {
                if (callbacks.onLeave)
                    callbacks.onLeave();
            } else if (lastHit && lastHit != previous && callbacks.onMove) {
                callbacks.onMove(*position);
            }
        });
    }

    /**
     * @brief 将原始光标监听附加到节点，供需要自行命中的控件使用。
     * @param node 监听器所属的节点。
     * @param onChange 游戏世界坐标。离窗、失焦或节点退出时传入 std::nullopt。
     */
    void attach(cocos2d::Node& node,
                std::function<void(std::optional<cocos2d::Vec2>)> onChange) {
        cursorChanged = std::move(onChange);
        auto mouse = cocos2d::EventListenerMouse::create();
        const auto updateCursor = [this](cocos2d::EventMouse* event) {
            // 桌面事件已将光标转换为游戏世界坐标。
            cursor = cocos2d::Vec2(event->getCursorX(), event->getCursorY());
            cursorChanged(cursor);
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
        node.setOnExitCallback([this, previous = node.getOnExitCallback()] {
            reset();
            if (previous)
                previous();
        });
#if CC_TARGET_PLATFORM == CC_PLATFORM_MAC ||   \
    CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || \
    CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
        // 鼠标离窗和窗口失焦不会产生可依赖的移动事件。
        node.schedule(
            [this](float) {
                if (!cursor) {
                    return;
                }
                auto view = static_cast<cocos2d::GLViewImpl*>(
                    cocos2d::Director::getInstance()->getOpenGLView());
                auto window = view->getWindow();
                if (!glfwGetWindowAttrib(window, GLFW_HOVERED) ||
                    !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
                    reset();
                }
            },
            "HoverListener.window");
#endif
    }

    std::optional<cocos2d::Vec2> getCursor() const { return cursor; }

    void reset() {
        if (cursor) {
            cursor.reset();
            cursorChanged(std::nullopt);
        }
    }

   private:
    std::optional<cocos2d::Vec2> cursor;
    std::function<void(std::optional<cocos2d::Vec2>)> cursorChanged;
};
