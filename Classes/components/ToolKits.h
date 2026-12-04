#pragma once

#include "cocos2d.h"
#include "ui/CocosGUI.h"
USING_NS_CC;

namespace TOOLKITS {
inline constexpr float MAP_WIDTH = 1340;
inline constexpr float MAP_HEIGHT = 888;
inline constexpr float FLOOR_GAP = 158;
inline constexpr float FIRST_ROW = 104;
inline constexpr float LANE_GAP = 178;
inline constexpr float FIRST_LANE = 136;
inline const Color4F PANEL(0.025f, 0.057f, 0.085f, 0.95f);
inline const Color4F LINE(0.28f, 0.50f, 0.56f, 0.64f);
inline const Color4F DIM(0.30f, 0.56f, 0.64f, 0.54f);
inline const Color4F REACHABLE(0.42f, 0.98f, 0.84f, 1.0f);
inline const Color4F VISITED(0.99f, 0.72f, 0.38f, 1.0f);
inline const Color4B TEXT_COLOR(231, 247, 249, 255);
inline const Color4B SUBTLE(159, 193, 203, 255);
inline const Color4B ACCENT(136, 243, 222, 255);
inline constexpr float TOPBAR_HEIGHT = 96.0f;
inline constexpr float TOPBAR_INSET = 32.0f;
inline constexpr float TOPBAR_STAT_GAP = 40.0f;

/**
 * @brief 绘制一个带边框的面板。
 * @param node 绘制的节点。
 * @param bottomLeft 面板的左下角坐标。
 * @param topRight 面板的右上角坐标。
 * @param fill 面板的填充颜色。
 * @param border 面板的边框颜色。
 */
inline void drawPanel(DrawNode& node,
                      Vec2 bottomLeft,
                      Vec2 topRight,
                      Color4F fill,
                      Color4F border) {
    node.drawSolidRect(bottomLeft, topRight, fill);
    node.drawRect(bottomLeft, topRight, border);
}

/**
 * @brief 在指定的父节点上添加一个文本标签。
 * @param parent 父节点。
 * @param text 标签文本。
 * @param size 字体大小。
 * @param position 标签位置。
 * @param color 标签颜色，默认为白色。
 * @param centered 是否居中对齐，默认为左对齐。
 * @return 返回创建的标签。
 */
inline Label* addLabel(Node& parent,
                       const std::string& text,
                       float size,
                       Vec2 position,
                       Color4B color = TEXT_COLOR,
                       bool centered = false) {
    auto label = Label::createWithSystemFont(text, "Arial", size);
    label->setPosition(position);
    label->setAnchorPoint({centered ? 0.5f : 0.0f, 0.5f});
    label->setTextColor(color);
    parent.addChild(label);
    return label;
}

/**
 * @brief 在指定的父节点上添加一个文本按钮。
 * @param parent 父节点。
 * @param text 按钮文本。
 * @param position 按钮位置。
 * @param fontSize 按钮文本的字体大小。
 * @param action 按钮点击时的回调函数。
 * @param zOrder 按钮的渲染顺序。
 * @return 返回创建的按钮。
 */
inline ui::Button* addTextButton(Node& parent,
                                 const std::string& text,
                                 Vec2 position,
                                 float fontSize,
                                 const std::function<void()>& action,
                                 int zOrder) {
    auto button = ui::Button::create();
    if (!button) {
        return nullptr;
    }
    button->setTitleText(text);
    button->setTitleFontSize(fontSize);
    button->setPosition(position);
    button->addClickEventListener([action](Ref*) { action(); });
    parent.addChild(button, zOrder);
    return button;
}

/**
 * @brief 在指定的父节点上添加一个按钮。
 * @param parent 父节点。
 * @param text 按钮文本。
 * @param position 按钮位置。
 * @param size 按钮大小。
 * @param action 按钮点击时的回调函数。
 * @param fontSize 按钮文字字号。
 * @return 返回创建的按钮。
 */
inline ui::Button* addButton(Node& parent,
                             const std::string& text,
                             Vec2 position,
                             Size size,
                             const std::function<void()>& action,
                             float fontSize = 32.0f) {
    auto frame = DrawNode::create();
    const Vec2 half(size.width / 2, size.height / 2);
    drawPanel(*frame, position - half, position + half,
              Color4F(.075f, .21f, .24f, 1), LINE);
    parent.addChild(frame);
    auto button = ui::Button::create();
    button->ignoreContentAdaptWithSize(false);
    button->setContentSize(size);
    button->setPosition(position);
    button->setTitleFontName("Arial");
    button->setTitleFontSize(fontSize);
    button->setTitleText(text);
    button->addClickEventListener([action](Ref*) { action(); });
    parent.addChild(button);
    return button;
}

/**
 * @brief 把按钮变成不可点击的灰色状态。
 * @param button 目标按钮，传 nullptr 时什么也不做。
 */
inline void disableButton(ui::Button* button) {
    if (!button) {
        return;
    }
    button->setEnabled(false);
    button->setTitleColor(Color3B(110, 110, 110));
}

/**
 * @brief 在指定的父节点上添加一张图片。
 * @param parent 父节点。
 * @param file 图片文件路径。
 * @param position 图片位置。
 * @param frame 图片显示的区域大小。
 */
inline Sprite* addArt(Node& parent,
                      const char* file,
                      Vec2 position,
                      Size frame = Size(1.0f, 1.0f)) {
    if (file) {
        if (auto picture = Sprite::create(file)) {
            auto size = picture->getContentSize();
            picture->setScale(
                std::min(frame.width / size.width, frame.height / size.height));
            picture->setPosition(position);
            parent.addChild(picture);
            return picture;
        }
    }
    return nullptr;
}

/**
 * @brief 在指定的父节点上添加一个背景图片，并根据父节点的大小进行缩放和居中。
 * @param parent 父节点。
 * @param file 背景图片文件路径。
 * @return 返回创建的背景图片精灵。
 */
inline cocos2d::Sprite* addBackground(Node& parent, const char* file) {
    auto background = Sprite::create(file);
    if (background) {
        const auto size = parent.getContentSize();
        const auto bgSize = background->getContentSize();
        background->setScale(
            std::max(size.width / bgSize.width, size.height / bgSize.height));
        background->setPosition(size.width / 2.0f, size.height / 2.0f);
        parent.addChild(background, -1);
    }
    return background;
}

inline cocos2d::LayerColor* addBackground(Node& parent, const Color4B& color) {
    auto background = cocos2d::LayerColor::create(
        color, parent.getContentSize().width, parent.getContentSize().height);
    if (background) {
        parent.addChild(background, -1);
    }
    return background;
}

inline cocos2d::LayerColor* addTopbarBackground(Node& parent) {
    return addBackground(parent, Color4B(18, 28, 42, 210));
}

inline Label* addTopbarStat(Node& parent, const char* iconFile, int value,
                            float scale = 1.0f) {
    auto item = Node::create();
    if (!item) {
        return nullptr;
    }
    // 固定宽度使数值变化时相邻状态项保持原位。
    item->setContentSize({200.0f * scale, parent.getContentSize().height});
    parent.addChild(item);
    const float centerY = item->getContentSize().height / 2.0f;
    const float iconSize = 60.0f * scale;
    if (auto art = addArt(*item, iconFile, {30.0f * scale, centerY})) {
        art->setScale(iconSize / art->getContentSize().width);
    }
    return addLabel(*item, std::to_string(value), 40.0f * scale,
                    {68.0f * scale, centerY});
}

/**
 * @brief  给场景盖一层全黑再淡出，做出 0.3 秒淡入效果。
 * @param scene 淡入的场景。
 * @param duration 淡入时间。
 */
inline void fadeIn(Node* scene, float duration = 0.3f) {
    const auto& size = scene->getContentSize();
    auto cover = LayerColor::create(Color4B(0, 0, 0, 255), size.width, size.height);
    scene->addChild(cover, 9999);//最高层级黑幕
    cover->runAction(Sequence::create(FadeOut::create(duration),
                                      RemoveSelf::create(), nullptr));
}


}  // namespace TOOLKITS
