#pragma once

#include "2d/CCNode.h"

#include <initializer_list>

// 顶栏作为 Node 加入场景，尺寸和父节点变化会影响排列。公有继承让引擎通过 Node 接口通知它，派生顶栏复用适配逻辑。
// 基类决定何时重新布局，子类决定摆放哪些控件。onSizeChanged 默认留空，允许没有额外排版需求的子类沿用默认行为。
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
    // protected 把排版钩子和布局类型开放给两种顶栏。外部只需设置尺寸，无须手动调用回调，否则可能在尺寸尚未更新时排版。
    virtual void onSizeChanged() {}

    // 对已有节点的引用表示布局项必须绑定对象。间距属于这一次排列，独立保存后同一节点可参与不同布局。
    struct Item {
        cocos2d::Node& node;
        float paddingBefore = 0.0f;
    };

    // 一组项目共享边距。initializer_list 只提供临时数组的视图，布局时应立即消费，不能假设复制列表就拥有所有元素。
    struct EdgeGroup {
        std::initializer_list<Item> items;
        // inset 表示左组或右组到顶栏对应边缘的距离。
        float inset = 0.0f;
    };

    // 聚合各组布局参数，按 const 引用传入避免改写配置。配置里的 Node& 仍指向可移动的节点，因此排版可以改变坐标。
    struct Layout {
        EdgeGroup left{};
        EdgeGroup center{};
        EdgeGroup right{};
    };

    // 每组按从左到右的顺序排布，首项忽略 paddingBefore。
    // 每个直属子节点只放进一组，顶栏宽度不足时，各组可能重叠。
    // const 约束布局描述，引用成员指向的节点仍可调整坐标。这是只读配置与可变显示对象并存的例子。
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

    // 左、中、右是同一排版维度的三个取值，使用枚举能排除同时指定两种对齐的歧义。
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
