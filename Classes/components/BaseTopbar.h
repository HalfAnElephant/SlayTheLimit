#pragma once

#include "2d/CCNode.h"

#include <initializer_list>

class BaseTopbar : public cocos2d::Node {
   public:
    float getWidth() const { return getContentSize().width; }

    float getHeight() const { return getContentSize().height; }

    void setWidth(float width) { setContentSize({width, getHeight()}); }

    void setHeight(float height) { resize({getWidth(), height}); }

    void useParentWidth() {
        followsParentWidth = true;
        fitParentWidth();
    }

    void setContentSize(const cocos2d::Size& size) override {
        followsParentWidth = false;
        resize(size);
    }

    void setParent(cocos2d::Node* parent) override {
        Node::setParent(parent);
        fitParentWidth();
    }

    using cocos2d::Node::visit;

    /**
     * @brief 在渲染前调整顶部状态栏的宽度以适应父节点的宽度。
     * 如果 followsParentWidth 为
     true，则在每次渲染前，顶部状态栏会检查其父节点的宽度，并将自身的宽度调整为父节点的宽度，以确保状态栏始终与父节点的宽度保持一致。
     * @note
     该方法会在每次渲染前被调用，因此可以确保状态栏在父节点尺寸发生变化时，能够及时调整自身的宽度。
     * @param renderer 渲染器对象，用于执行渲染操作。
     * @param parentTransform
     �节点的变换矩阵，用于计算状态栏在父节点中的位置和缩放。
     * @param parentFlags 父节点的渲染标志，用于控制渲染行为。
     */
    void visit(cocos2d::Renderer* renderer,
               const cocos2d::Mat4& parentTransform,
               uint32_t parentFlags) override {
        // 父节点改变尺寸时，绘制前同步宽度并重新布局。
        fitParentWidth();
        Node::visit(renderer, parentTransform, parentFlags);
    }

   protected:
    virtual void onSizeChanged() {}

    struct Item {
        cocos2d::Node& node;
        float paddingBefore = 0.0f;
    };

    struct EdgeGroup {
        std::initializer_list<Item> items{};
        // inset 表示左组或右组到顶栏对应边缘的距离。
        float inset = 0.0f;
    };

    struct Layout {
        EdgeGroup left{};
        EdgeGroup center{};
        EdgeGroup right{};
    };

    // 每组按从左到右的顺序排布，首项忽略 paddingBefore。
    // 每个直属子节点只放进一组，顶栏宽度不足时，各组可能重叠。
    void layoutItems(const Layout& layout) {
        layoutGroup(AlignmentEnum::LEFT, layout.left);
        layoutGroup(AlignmentEnum::CENTER, layout.center);
        layoutGroup(AlignmentEnum::RIGHT, layout.right);
    }

   private:
    void fitParentWidth() {
        if (followsParentWidth) {
            const auto* parent = getParent();
            resize(
                {parent ? parent->getContentSize().width : 0.0f, getHeight()});
        }
    }

    void resize(const cocos2d::Size& size) {
        if (!getContentSize().equals(size)) {
            Node::setContentSize(size);
            onSizeChanged();
        }
    }

    enum class AlignmentEnum { LEFT, CENTER, RIGHT };

    void layoutGroup(AlignmentEnum alignment, const EdgeGroup& group) {
        const auto& [items, horizontalInset] = group;
        const auto& size = getContentSize();
        float rowWidth = 0.0f;
        for (const auto& item : items) {
            CCASSERT(item.node.getParent() == this,
                     "Topbar item must be a direct child");
            if (&item != items.begin()) {
                rowWidth += item.paddingBefore;
            }
            rowWidth += item.node.getBoundingBox().size.width;
        }

        float x = horizontalInset;
        switch (alignment) {
            case AlignmentEnum::LEFT:
                break;
            case AlignmentEnum::CENTER:
                x = (size.width - rowWidth) / 2.0f;
                break;
            case AlignmentEnum::RIGHT:
                x = size.width - horizontalInset - rowWidth;
                break;
        }

        for (const auto& item : items) {
            if (&item != items.begin()) {
                x += item.paddingBefore;
            }
            const auto bounds = item.node.getBoundingBox();
            const float offsetX = x - bounds.getMinX();
            const float offsetY = size.height / 2.0f - bounds.getMidY();
            item.node.setPosition(item.node.getPosition() +
                                  cocos2d::Vec2(offsetX, offsetY));
            x += bounds.size.width;
        }
    }

    bool followsParentWidth = true;
};
