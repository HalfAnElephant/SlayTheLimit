#include "view/SharedGame.h"

#include "base/CCAsyncTaskPool.h"
#include "components/ToolKits.h"
#include "network/FrameCodec.h"
#include "network/LanRoom.h"
#include "renderer/CCCallbackCommand.h"

#include <atomic>
#include <limits>
#include <memory>

namespace lan {
namespace {
using namespace cocos2d;
using namespace std::chrono_literals;
using Clock = LanRoom::Clock;
unsigned revision = 1;
unsigned published = 0;
unsigned pressed = 0;
unsigned displayed = 0;
unsigned stream = 0;
bool injecting = false;
bool coding = false;
Clock::time_point lastFrame, pressedAt;
Scene* previous = nullptr;

// 一帧的版本、声音、尺寸和像素需要一一对应。独立保存这组数据能避免截图完成时误用下一帧的版本号。
// ready 用于通知消费者何时可以读取，像素容器仍需在交接期间保持有效。
struct Capture {
    unsigned revision;
    FrameSound sound;
    int width = 0, height = 0;
    Pixels pixels;
    std::atomic_bool ready = false;
};

std::shared_ptr<Capture> pending;

void dispatch(const TouchInput& input) {
    auto view = Director::getInstance()->getOpenGLView();
    const auto rect = view->getViewPortRect();
    float x = rect.origin.x + input.x * view->getScaleX();
    float y = rect.origin.y + input.y * view->getScaleY();
    intptr_t finger = -822;
    injecting = true;
    switch (input.action) {
        case 'D': view->handleTouchesBegin(1, &finger, &x, &y); break;
        case 'M': view->handleTouchesMove(1, &finger, &x, &y); break;
        case 'U': view->handleTouchesEnd(1, &finger, &x, &y); break;
        case 'C': view->handleTouchesCancel(1, &finger, &x, &y); break;
    }
    injecting = false;
}

void cancelPress() {
    if (pressed) dispatch({'C', pressed, 0, 0});
    pressed = 0;
    ++revision;
}

void capture() {
    static CaptureScreenCallbackCommand command;
    pending = std::make_shared<Capture>();
    pending->revision = revision;
    pending->sound = sound::takeFrameSound();
    command.init(std::numeric_limits<float>::max());
    // Metal 在 GPU 完成回调中交付像素，不能在该线程触碰场景或网络会话。
    command.func = [target = std::weak_ptr<Capture>(pending)](const unsigned char* data, int width, int height) {
        auto result = target.lock();
        if (!result) return;
        if (data && width > 0 && height > 0 && width <= 8192 && height <= 8192) {
            result->width = width;
            result->height = height;
            result->pixels.assign(data, data + static_cast<size_t>(width) * height * 4);
        }
        result->ready = true;
    };
    Director::getInstance()->getRenderer()->addCommand(&command);
}

void encode(LanRoom& room) {
    auto source = std::move(pending);
    if (source->revision != revision || source->pixels.empty()) return;
    coding = true;
    auto jpeg = std::make_shared<std::string>();
    AsyncTaskPool::getInstance()->enqueue(AsyncTaskPool::TaskType::TASK_NETWORK,
        [&room, jpeg, id = revision, cues = source->sound, session = stream](void*) {
            if (session != stream) return;
            coding = false;
            if (id != revision || jpeg->empty() || !room.canSendFrame() ||
                !previous || previous != Director::getInstance()->getRunningScene() || previous->getChildByName("lanLobby")) return;
            room.sendFrame(id, *jpeg, cues);
            published = id;
            lastFrame = Clock::now();
        }, nullptr, [source, jpeg] {
            *jpeg = compressFrame(source->pixels, source->width, source->height);
        });
}

void drawFrame(Node& screen, Pixels& pixels, unsigned id) {
    auto image = static_cast<Sprite*>(screen.getChildByName("picture"));
    if (!image) {
        auto texture = new Texture2D();
        bool ok = texture->initWithData(pixels.data(), pixels.size(), backend::PixelFormat::RGBA8888,
                                        FRAME_WIDTH, FRAME_HEIGHT, {FRAME_WIDTH, FRAME_HEIGHT});
        if (ok) image = Sprite::createWithTexture(texture);
        texture->release();
        if (!image) return;
        image->setAnchorPoint(Vec2::ZERO);
        image->setScale(screen.getContentSize().width / image->getContentSize().width);
        screen.addChild(image, 0, "picture");
    } else {
        if (!image->getTexture()->updateWithData(pixels.data(), 0, 0, FRAME_WIDTH, FRAME_HEIGHT)) return;
    }
    image->setVisible(true);
    screen.getChildByName("waiting")->setVisible(false);
    displayed = id;
    lastFrame = Clock::now();
}
}  // namespace

bool isPartnerInput() { return injecting; }

void watchLocalInput() {
    auto events = Director::getInstance()->getEventDispatcher();
    auto touch = EventListenerTouchOneByOne::create();
    touch->onTouchBegan = [](Touch*, Event*) {
        if (!injecting) cancelPress();
        return !injecting;
    };
    touch->onTouchEnded = touch->onTouchCancelled = [](Touch*, Event*) { ++revision; };
    touch->setSwallowTouches(false);
    events->addEventListenerWithFixedPriority(touch, -100);
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [](EventKeyboard::KeyCode, Event*) { ++revision; };
    events->addEventListenerWithFixedPriority(keyboard, -100);
    auto mouse = EventListenerMouse::create();
    mouse->onMouseScroll = [](EventMouse*) { ++revision; };
    events->addEventListenerWithFixedPriority(mouse, -100);
}

void resetStream() {
    ++stream;
    sound::takeFrameSound();
    cancelPress();
    pending.reset();
    coding = false;
    previous = nullptr;
    published = displayed = 0;
    lastFrame = {};
}

void updateHost(LanRoom& room, Scene& scene, bool playable) {
    auto now = Clock::now();
    if (previous != &scene) {
        resetStream();
        previous = &scene;
    }
    if (pressed && (!playable || pressed != revision || now - pressedAt > 4s)) cancelPress();
    TouchInput input{};
    if (room.takeTouch(input) && playable && input.revision == revision && published == revision) {
        if (input.action == 'D' && !pressed && now - lastFrame < 2s &&
            Director::getInstance()->getOpenGLView()->getAllTouches().empty()) {
            pressed = revision;
            pressedAt = now;
            dispatch(input);
        } else if (pressed && input.action != 'D') {
            dispatch(input);
            if (input.action != 'M') { pressed = 0; ++revision; }
        }
    }
    if (!playable) {
        sound::takeFrameSound();
        if (published || coding) resetStream();
        pending.reset();
        if (room.canSendFrame() && now - lastFrame > 500ms) {
            room.sendFrame(0, {});
            lastFrame = now;
        }
        return;
    }
    if (!room.canSendFrame() || coding) return;
    if (pending) {
        if (pending->ready) encode(room);
    } else if (published != revision || now - lastFrame >= 80ms) {
        capture();
    }
}

void showGuestScreen(LanRoom& room, Node& layer) {
    TOOLKITS::addBackground(layer, "backgrounds/context-archive.png");
    layer.addChild(LayerGradient::create({5, 17, 40, 170}, {8, 18, 40, 97}));
    auto screen = ui::Layout::create();
    screen->setContentSize({1728, 972});
    screen->setPosition({96, 9});
    screen->setTouchEnabled(true);
    layer.addChild(screen, 0, "screen");
    auto waiting = TOOLKITS::addLabel(*screen, "已入房 · 等待房主开战", 39,
                                       {864, 486}, Color4B::WHITE, true);
    waiting->setName("waiting");
    TOOLKITS::addArt(*waiting, "ui/compass.png", {waiting->getContentSize().width * .5f, 182}, {159, 159});
    TOOLKITS::addLabel(*waiting, "房主选择双人训练或远征后，你会自动进入选角。请在右侧选择角色并准备。",
        30, {waiting->getContentSize().width * .5f, -70}, {255, 231, 171, 255}, true);
    TOOLKITS::addLabel(*waiting, "使用右侧手牌，点击敌人选择目标。双方都结束回合后，敌人才会行动。",
        29, {waiting->getContentSize().width * .5f, -134}, Color4B::WHITE, true);
    screen->addTouchEventListener([&room, screen, held = 0u](Ref*, ui::Widget::TouchEventType type) mutable {
        using Type = ui::Widget::TouchEventType;
        if (type == Type::BEGAN) {
            if (!displayed || Clock::now() - lastFrame > 2s) return;
            held = displayed;
        }
        if (!held) return;
        auto point = screen->convertToNodeSpace(type == Type::BEGAN ? screen->getTouchBeganPosition() :
            type == Type::MOVED ? screen->getTouchMovePosition() : screen->getTouchEndPosition());
        char action = type == Type::BEGAN ? 'D' : type == Type::MOVED ? 'M' : type == Type::ENDED ? 'U' : 'C';
        if (!Rect(Vec2::ZERO, screen->getContentSize()).containsPoint(point)) action = 'C';
        int x = std::clamp(static_cast<int>(point.x / .9f), 0, 1919);
        int y = std::clamp(static_cast<int>((972 - point.y) / .9f), 0, 1079);
        room.sendTouch({action, held, x, y});
        if (action == 'U' || action == 'C') held = 0;
    });
    TOOLKITS::addLabel(layer, "房间 " + std::to_string(room.getRoom().id) + "    /    队友", 33,
                       {110, 1032}, {255, 231, 171, 255});
    auto status = TOOLKITS::addLabel(layer, "", 29, {878, 1032}, Color4B::WHITE, true);
    status->setName("link");
    TOOLKITS::addButton(layer, "音量", {1362, 1030}, {184, 84}, [&layer] {
        auto overlay = TOOLKITS::addOverlay(layer);
        TOOLKITS::addPanel(*overlay, {960, 538}, {1130, 530});
        TOOLKITS::addHeading(*overlay, "本机音量", {960, 798});
        sound::addControls(*overlay, 577);
        auto close = [overlay] { overlay->removeFromParent(); };
        TOOLKITS::addButton(*overlay, "返回", {960, 371}, {340, 80}, close);
        TOOLKITS::onEscape(*overlay, close);
    }, 30, TOOLKITS::ButtonStyleEnum::BACK);
}

void updateGuest(LanRoom& room, Node& layer) {
    auto screen = layer.getChildByName("screen");
    if (!screen) return;
    auto status = static_cast<Label*>(layer.getChildByName("link"));
    status->setString(!displayed ? "等待共享画面" : Clock::now() - lastFrame > 2s ?
        "画面更新中，操作已暂停" : "右侧是你的角色  ·  各自出牌，长按看牌");
    std::string jpeg;
    unsigned id;
    FrameSound cues;
    if (coding || !room.takeFrame(id, jpeg, cues)) return;
    if (id == 0) {
        sound::playMusic(sound::MusicEnum::TITLE);
        displayed = 0;
        if (auto image = screen->getChildByName("picture")) image->setVisible(false);
        auto hint = static_cast<Label*>(screen->getChildByName("waiting"));
        hint->setString("等待房主选择模式或返回游戏");
        hint->setVisible(true);
        return;
    }
    coding = true;
    auto pixels = std::make_shared<Pixels>();
    AsyncTaskPool::getInstance()->enqueue(AsyncTaskPool::TaskType::TASK_NETWORK,
        [session = stream, pixels, id, cues](void*) {
            if (session != stream) return;
            coding = false;
            auto scene = Director::getInstance()->getRunningScene();
            auto layer = scene ? scene->getChildByName("lanLobby") : nullptr;
            auto screen = layer ? layer->getChildByName("screen") : nullptr;
            if (!screen) return;
            if (pixels->empty()) {
                displayed = 0;
                if (auto picture = screen->getChildByName("picture")) picture->setVisible(false);
                auto hint = static_cast<Label*>(screen->getChildByName("waiting"));
                hint->setString("画面解码失败，正在等待下一帧");
                hint->setVisible(true);
                return;
            }
            drawFrame(*screen, *pixels, id);
            sound::playFrameSound(cues);
        }, nullptr, [pixels, jpeg = std::move(jpeg)] {
            *pixels = expandFrame(jpeg);
        });
}
}  // namespace lan
