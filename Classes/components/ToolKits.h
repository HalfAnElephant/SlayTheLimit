#pragma once
// 通用控件创建函数用命名空间分组，调用者无需构造工具对象。传入父节点可以明确节点挂到何处，资源路径的大小写要与打包文件一致。

#include "cocos2d.h"
#include "HoverListener.h"
#include "view/Sound.h"
#include <memory>
#include <string_view>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "ui/CocosGUI.h"
USING_NS_CC;

namespace TOOLKITS {
inline constexpr float MAP_WIDTH = 1920;
inline constexpr float TOPBAR_HEIGHT = 72;
inline constexpr float MAP_HEIGHT = 1080 - TOPBAR_HEIGHT;
inline constexpr float FLOOR_GAP = 195;
inline constexpr float FIRST_ROW = 140;
inline constexpr float LANE_GAP = 186;
inline constexpr float FIRST_LANE = 402;
inline const Color4F PANEL(0.025f, 0.057f, 0.085f, 0.95f);
inline const Color4F LINE(0.28f, 0.50f, 0.56f, 0.64f);
inline const Color4F DIM(0.30f, 0.56f, 0.64f, 0.54f);
inline const Color4F REACHABLE(0.02f, 0.52f, 0.49f, 1.0f);
inline const Color4F VISITED(0.83f, 0.35f, 0.14f, 1.0f);
inline const Color4B TEXT_COLOR(34, 60, 67, 255);
inline const Color4B SUBTLE(64, 87, 94, 255);
inline const Color4B ACCENT(8, 106, 105, 255);
inline constexpr float TOPBAR_INSET = 32.0f;
inline constexpr float TOPBAR_STAT_GAP = 40.0f;

// 按用途选择外观，统一调整主题时可保留各场景的点击行为。
enum class ButtonStyleEnum { ACTION, BACK, PRIMARY };

// 素材切片以像素标注，Cocos 的纹理坐标使用点。先还原像素比例，再按目标尺寸缩放边框。
inline void sizeFrame(ui::Scale9Sprite& frame, Size size, float scale) {
    scale *= Director::getInstance()->getContentScaleFactor();
    frame.setScale(scale);
    frame.setContentSize({size.width / scale, size.height / scale});
    frame.setPosition(size.width * .5f, size.height * .5f);
}

inline ui::Scale9Sprite* addFrame(Node& parent, const char* file, Rect pixels, float scale) {
    auto frame = ui::Scale9Sprite::create(CC_RECT_PIXELS_TO_POINTS(pixels), file);
    CCASSERT(frame && pixels.getMaxX() <= frame->getTexture()->getPixelsWide() &&
             pixels.getMaxY() <= frame->getTexture()->getPixelsHigh(), "UI slice outside texture");
    sizeFrame(*frame, parent.getContentSize(), scale);
    parent.addChild(frame, -1);
    return frame;
}

inline void divider(Node& parent, Vec2 center, float width) {
    auto line = DrawNode::create();
    const Color4F gold(.68f, .47f, .19f, .69f);
    line->drawSegment({-width / 2, 0}, {-14, 0}, 1, gold);
    line->drawSegment({14, 0}, {width / 2, 0}, 1, gold);
    const Vec2 points[] = {{-8, 0}, {0, 6}, {8, 0}, {0, -6}};
    line->drawSolidPoly(points, 4, gold);
    line->setPosition(center);
    parent.addChild(line);
}

inline Node* addPanel(Node& parent, Vec2 center, Size size) {
    auto panel = Node::create();
    panel->setAnchorPoint(Vec2::ANCHOR_MIDDLE);
    panel->setContentSize(size);
    panel->setPosition(center);
    parent.addChild(panel);
    if (size.height >= 300) {
        const float w = size.width, h = size.height;
        auto trim = DrawNode::create();
        trim->drawSolidRect({10, -7}, {w - 10, h - 17}, {.03f, .08f, .16f, .22f});
        panel->addChild(trim, -2);
        // 在纸张上叠印淡淡的塔影，给文字保留足够对比度。
        if (auto print = Sprite::create("cg/approaching-the-limit-tower.png")) {
            const auto art = print->getContentSize();
            const float scale = std::max((w - 48) / art.width, (h - 48) / art.height);
            const Size crop((w - 48) / scale, (h - 48) / scale);
            print->setTextureRect({(art.width - crop.width) / 2, (art.height - crop.height) / 2,
                                   crop.width, crop.height});
            print->setScale(scale);
            print->setPosition(w / 2, h / 2);
            print->setOpacity(22);
            panel->addChild(print);
        }
        auto border = DrawNode::create();
        const Vec2 corners[] = {{22, 41}, {41, 22}, {w - 41, 22}, {w - 22, 41},
                                {w - 22, h - 41}, {w - 41, h - 22}, {41, h - 22}, {22, h - 41}};
        border->drawPoly(corners, 8, true, {.69f, .47f, .21f, .48f});
        panel->addChild(border);
    }
    addFrame(*panel, "ui/paper.png", {58, 58, 396, 396}, std::min(1.f, size.height / 248));
    return panel;
}

inline ui::Layout* addOverlay(Node& parent, std::uint8_t opacity = 141) {
    auto layer = ui::Layout::create();
    layer->setContentSize(parent.getContentSize());
    layer->setTouchEnabled(true);
    layer->setSwallowTouches(true);
    layer->setBackGroundColorType(ui::Layout::BackGroundColorType::SOLID);
    layer->setBackGroundColor({8, 21, 44});
    layer->setBackGroundColorOpacity(opacity);
    parent.addChild(layer, 100);
    return layer;
}

inline void hover(Node& node, std::function<void()> enter,
                  std::function<void()> leave) {
    auto listener = std::make_shared<HoverListener>();
    listener->attachHover(node, {
        [enter](Vec2) { enter(); }, std::move(leave), {}});
    // HoverListener 的回调引用自身，生命周期跟随所属节点。
    auto previous = node.getOnExitCallback();
    node.setOnExitCallback([listener, previous] { if (previous) previous(); });
}

// 没有鼠标的设备也可查看详情。长按、拖动和系统取消都不触发短按。
inline void tapOrInspect(ui::Widget& widget, std::function<void()> tap,
                         std::function<void()> inspect) {
    widget.addTouchEventListener([&widget, tap, inspect](Ref*, ui::Widget::TouchEventType event) {
        using Type = ui::Widget::TouchEventType;
        if (event == Type::BEGAN) {
            widget.scheduleOnce([&widget, inspect](float) {
                if (widget.isHighlighted()) inspect();
            }, .36f, "inspect");
        } else if (event == Type::MOVED) {
            if (widget.getTouchBeganPosition().distance(widget.getTouchMovePosition()) > 24)
                widget.unschedule("inspect");
        } else {
            bool clicked = event == Type::ENDED && widget.isScheduled("inspect");
            widget.unschedule("inspect");
            if (clicked) tap();
        }
    });
}

inline void blockGameShortcuts(Node& layer) {
    auto keys = EventListenerKeyboard::create();
    keys->onKeyPressed = [](EventKeyboard::KeyCode key, Event* event) {
        if (key != EventKeyboard::KeyCode::KEY_ESCAPE) event->stopPropagation();
    };
    layer.getEventDispatcher()->addEventListenerWithSceneGraphPriority(keys, &layer);
}

inline void onEscape(Node& node, std::function<void()> close) {
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [close](EventKeyboard::KeyCode key, Event* event) {
        if (key != EventKeyboard::KeyCode::KEY_ESCAPE) return;
        event->stopPropagation();
        sound::play(sound::EffectEnum::BACK);
        close();
    };
    node.getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, &node);
}

inline bool reducedMotion() {
    auto prefs = UserDefault::getInstance();
    return prefs && prefs->getBoolForKey("reduceMotion", false);
}

inline void onAdvance(Node& node, std::function<void()> advance) {
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [advance](EventKeyboard::KeyCode key, Event* event) {
        using Key = EventKeyboard::KeyCode;
        if (key != Key::KEY_SPACE && key != Key::KEY_ENTER && key != Key::KEY_RIGHT_ARROW) return;
        event->stopPropagation();
        sound::play(sound::EffectEnum::TAP);
        advance();
    };
    node.getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, &node);
}

inline void animatePanel(Node& panel) {
    if (reducedMotion()) return;
    panel.setScale(.95f);
    panel.runAction(EaseSineOut::create(ScaleTo::create(.18f, 1)));
}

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

inline Label* fittedLabel(Node& parent, const std::string& text, float fontSize, Vec2 center,
                          Size bounds, Color4B color = TEXT_COLOR) {
    auto label = addLabel(parent, text, fontSize, center, color, true);
    label->setDimensions(bounds.width, bounds.height);
    label->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    label->setOverflow(Label::Overflow::SHRINK);
    return label;
}

inline Node* addHeading(Node& parent, const std::string& title, Vec2 center,
                        float width = 640, float height = 94) {
    auto banner = Node::create();
    banner->setContentSize({width, height});
    banner->setAnchorPoint(Vec2::ANCHOR_MIDDLE);
    banner->setPosition(center);
    parent.addChild(banner);
    addFrame(*banner, "ui/banner.png", {58, 12, 340, 56}, height / 80);
    auto label = fittedLabel(*banner, title, height * .45f, {width * .5f, height * .51f},
                             {width - (width >= 490 ? 2.25f * height : 132.f), height - 19},
                             {255, 242, 194, 255});
    label->enableShadow({8, 19, 43, 255}, {0,-2});
    if (width >= 490) {
        auto stars = DrawNode::create();
        for (float x : {height * .92f, width - height * .92f}) {
            const Vec2 points[] = {{x - 7, 0}, {x, 10}, {x + 7, 0}, {x, -10}};
            stars->drawSolidPoly(points, 4, {1, .81f, .39f, .9f});
        }
        stars->setPositionY(height / 2);
        banner->addChild(stars);
    }
    return banner;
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
                             float fontSize = 32.0f,
                             ButtonStyleEnum style = ButtonStyleEnum::ACTION) {
    auto button = ui::Button::create();
    const bool primary = style == ButtonStyleEnum::PRIMARY;
    const auto file = primary ? "ui/start.png" :
        style == ButtonStyleEnum::BACK ? "ui/back.png" : "ui/button.png";
    button->setCascadeOpacityEnabled(true);
    button->ignoreContentAdaptWithSize(false);
    button->setPressedActionEnabled(true);
    button->setContentSize(size);
    button->setPosition(position);
    auto skin = addFrame(*button, file, {46, 12, 364, 56}, size.height / 80);
    skin->setName("skin");
    const Color3B color = primary ? Color3B(61, 34, 16) : Color3B(255, 255, 242);
    button->setTitleColor(color);
    auto title = button->getTitleRenderer();
    title->setSystemFontName("Arial");
    title->enableShadow(primary ? Color4B(255,246,172,225) : Color4B(8,35,56,255), {0,-2});
    button->setTitleFontSize(fontSize);
    button->setTitleText(text);
    title->setDimensions(size.width - 54, size.height - 15);
    title->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    title->setOverflow(Label::Overflow::SHRINK);

    // 若调用方替换点击回调，仍在有效松手时反馈。滑出按钮取消时不响。
    button->addTouchEventListener([style](Ref*, ui::Widget::TouchEventType event) {
        if (event == ui::Widget::TouchEventType::ENDED)
            sound::play(style == ButtonStyleEnum::BACK ? sound::EffectEnum::BACK : sound::EffectEnum::TAP);
    });
    button->addClickEventListener([action](Ref*) { action(); });
    parent.addChild(button);
    hover(*button, [button, primary] {
        if (!button->isEnabled()) return;
        button->setTitleColor(primary ? Color3B(119, 47, 9) : Color3B(255, 241, 146));
        if (reducedMotion()) return;
        button->stopActionByTag(901);
        auto zoom = ScaleTo::create(.09f, 1.035f);
        zoom->setTag(901);
        button->runAction(zoom);
    }, [button, color] {
        button->stopActionByTag(901);
        button->setScale(1);
        if (button->isEnabled()) button->setTitleColor(color);
    });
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
    if (auto skin = dynamic_cast<ui::Scale9Sprite*>(button->getChildByName("skin"))) {
        skin->setState(ui::Scale9Sprite::State::GRAY);
        skin->setColor({148, 148, 148});
    }
    button->setTitleColor(Color3B(240, 243, 246));
    button->getTitleRenderer()->enableShadow({6, 18, 38, 255}, {0, -2});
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

inline ui::Button* iconButton(Node& parent, const char* file, Vec2 center, float size,
                              const std::function<void()>& click) {
    auto button = ui::Button::create();
    button->ignoreContentAdaptWithSize(false);
    float hitSize = size;
#ifdef CC_PLATFORM_MOBILE
    hitSize = std::max(96.f, size);
#endif
    button->setContentSize({hitSize,hitSize});
    button->setAnchorPoint({.5f,.5f});
    button->setPosition(center);
    button->setCascadeOpacityEnabled(true);
    TOOLKITS::addArt(*button, file, {hitSize/2,hitSize/2}, {size,size});
    if (click) button->addClickEventListener([click](Ref*) {
        sound::play(sound::EffectEnum::TAP);
        click();
    });
    parent.addChild(button,25);
    return button;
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
    return addBackground(parent, Color4B(23, 32, 50, 229));
}

inline Label* addTopbarStat(Node& parent, const char* iconFile, int value,
                            float scale = .75f) {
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
    const bool health = std::string_view(iconFile) == "hud/heart.png";
    auto tip = addPanel(*item, {health ? 144.f : 94.f, -54}, {316, 86});
    addLabel(*tip, health ? "额度  ·  耗尽后旅程结束" : "金币  ·  在商店购买补给",
             23, {158, 43}, TEXT_COLOR, true);
    tip->setVisible(false);
    hover(*item, [tip] { tip->setVisible(true); }, [tip] { tip->setVisible(false); });
    auto label = addLabel(*item, std::to_string(value), 40.0f * scale,
                          {68.0f * scale, centerY},
                          health ? Color4B(255,126,113,255) : Color4B(255,219,101,255));
    label->setDimensions(132.f * scale, centerY * 1.58f);
    label->setVerticalAlignment(TextVAlignment::CENTER);
    label->setOverflow(Label::Overflow::SHRINK);
    label->enableShadow();
    return label;
}

/**
 * @brief  场景淡入。
 * @param scene 淡入的场景。
 * @param duration 淡入时间。
 */
inline void fadeIn(Node* scene, float duration = 0.3f) {
    if (reducedMotion()) return;
    const auto& size = scene->getContentSize();
    auto cover = LayerColor::create(Color4B(244, 249, 234, 220), size.width, size.height);
    scene->addChild(cover, 9999);
    cover->runAction(Sequence::create(FadeOut::create(duration),
                                      RemoveSelf::create(), nullptr));
}


}  // namespace TOOLKITS
