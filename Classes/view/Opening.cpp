#include "view/Opening.h"

#include "base/CCAsyncTaskPool.h"
#include "base/ZipUtils.h"
#include "components/ToolKits.h"
#include "decode.h"

#include <atomic>
#include <cstdlib>
#include <memory>
#include <vector>

namespace {
using namespace cocos2d;
using namespace TOOLKITS;
constexpr int WIDTH = 1280;
constexpr int HEIGHT = 544;
constexpr int FPS = 24;
constexpr int FRAME_COUNT = 54 * FPS;
constexpr int REEL_SIZE = 3 * FPS;

// start 标识本幕起点，still 指定静态展示的画面。把两个时间位置分开，减弱动态效果时仍可选择能看清动作结果的帧。
struct Shot {
    int start;
    int still;
};

// 减弱动态效果时保留关键动作的结果和每一句字幕，避开冲击时的闪光。
constexpr Shot SHOTS[] = {
    {0, 99}, {138, 176}, {222, 248}, {273, 301}, {320, 348}, {385, 418},
    {462, 504}, {530, 566}, {606, 620}, {634, 650}, {674, 693}, {707, 723},
    {729, 741}, {768, 786}, {794, 825}, {848, 875}, {908, 930}, {946, 955},
    {987, 1042}, {1068, 1098}, {1110, 1131}, {1185, 1262}
};
static_assert([] {
    int end = FRAME_COUNT;
    for (int i = static_cast<int>(std::size(SHOTS)) - 1; i >= 0; --i) {
        if (SHOTS[i].start > SHOTS[i].still || SHOTS[i].still >= end) return false;
        end = SHOTS[i].start;
    }
    return end == 0 && FRAME_COUNT % REEL_SIZE == 0;
}());

// 压缩数据、读档对象和像素缓存需要一起存活。成员按声明逆序销毁，reel 会先于 bytes 释放，避免读档对象比底层数据活得更久。
// ready 用于跨线程通知，原子标志本身不能使 pixels 的任意并发写入变安全，读取仍须遵守发布顺序。
struct FilmBuffer {
    Data bytes;
    std::unique_ptr<ZipFile> reel;
    std::vector<unsigned char> pixels;
    int loaded = -1;
    std::atomic_bool ready = false;

    bool decode(int frame, const std::string& path) {
        if (loaded != frame / REEL_SIZE) {
            if (path.empty()) return false;
            // ZipFile 借用整段数据，换段前先释放旧索引。
            reel.reset();
            bytes = FileUtils::getInstance()->getDataFromFile(path);
            if (bytes.isNull()) return false;
            reel.reset(ZipFile::createWithBuffer(bytes.getBytes(), static_cast<unsigned long>(bytes.getSize())));
            if (!reel) return false;
            loaded = frame / REEL_SIZE;
        }
        ssize_t size = 0;
        const auto name = std::to_string(frame % REEL_SIZE) + ".webp";
        std::unique_ptr<unsigned char, decltype(&std::free)> image(reel->getFileData(name, &size), std::free);
        int width = 0, height = 0;
        if (!image || size <= 0 || !WebPGetInfo(image.get(), size, &width, &height) ||
            width != WIDTH || height != HEIGHT) return false;
        pixels.resize(WIDTH * HEIGHT * 4);
        return WebPDecodeRGBAInto(image.get(), size, pixels.data(), pixels.size(), WIDTH * 4) != nullptr;
    }
};

// 片头需要承载画面、字幕和交互，继承 ui::Layout 后可以作为一层叠加在场景内。final 固定这一层的实现，init 仍覆盖引擎虚函数。
// 先检查父类初始化。失败时不能继续挂子节点，创建宏可沿用引擎的失败处理流程。
class Opening final : public ui::Layout {
public:
    CREATE_FUNC(Opening);
    bool init() override {
        if (!ui::Layout::init()) return false;
        setName("opening");
        setContentSize({1920, 1080});
        setTouchEnabled(true);
        setSwallowTouches(true);
        addBackground(*this, {3, 6, 14, 255});
        controls = Node::create();
        addChild(controls, 1);
        addLabel(*controls, "序章    /    未署名的请求", 30, {65, 1014}, {238, 214, 164, 255});
        auto rail = DrawNode::create();
        rail->drawSolidRect({62, 64}, {871, 68}, {.21f, .25f, .34f, 1});
        for (int frame : {138, 320, 462, 606, 794, 908, 1068, 1185})
            rail->drawDot({62 + 809.f * frame / FRAME_COUNT, 66}, 4, {.7f, .67f, .54f, 1});
        controls->addChild(rail);
        progress = LayerColor::create({249, 211, 136, 255}, 809, 4);
        progress->setAnchorPoint({0, 0});
        progress->setScaleX(0);
        progress->setPosition(62, 64);
        controls->addChild(progress);
        auto mute = control(1012, 228, musicLabel());
        mute->addClickEventListener([this, mute](Ref*) {
            sound::toggleMusic();
            mute->setTitleText(musicLabel());
            reveal();
        });
        control(1240, 220, "逐幕阅读")->addClickEventListener([this](Ref*) { readInstead(); });
        toggle = control(1460, 178, "暂停");
        toggle->addClickEventListener([this](Ref*) { pauseFilm(); });
        control(1724, 255, "跳过序章")->addClickEventListener([this](Ref*) { close(); });
        onEscape(*this, [this] { close(); });
        onAdvance(*this, [this] { pauseFilm(); });
        addClickEventListener([this](Ref*) { reveal(); });
        auto mouse = EventListenerMouse::create();
        mouse->onMouseMove = [this](EventMouse*) { reveal(); };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse, this);
        request(0);
        scheduleUpdate();
        return true;
    }

    std::function<void()> reader;

    void update(float dt) override {
        if (picture) {
            const float clock = sound::openingTime();
            if (paused) return;
            if (clock < 0 && (waiting += dt) < 1.f) return;
            elapsed = std::max(elapsed + dt, clock);
            if (elapsed >= static_cast<float>(FRAME_COUNT) / FPS) { close(); return; }
            progress->setScaleX(elapsed * FPS / FRAME_COUNT);
            if (!reduced && (idle += dt) > 4.f) controls->setVisible(false);
        }
        const int current = static_cast<int>(elapsed * FPS);
        if (current < pending || !buffer->ready) return;
        const bool first = !picture;
        if (!display()) { readInstead(); return; }
        if (first) {
            sound::playMusic(sound::MusicEnum::OPENING);
            if (paused) sound::pauseOpening(true);
        }
        request(std::max(current, pending + 1));
    }

private:
    const bool reduced = reducedMotion();
    bool paused = false;
    float elapsed = 0, idle = 0, waiting = 0;
    int pending = 0;
    Node* controls = nullptr;
    LayerColor* progress = nullptr;
    ui::Button* toggle = nullptr;
    Sprite* picture = nullptr;
    std::shared_ptr<FilmBuffer> buffer = std::make_shared<FilmBuffer>();

    void request(int frame) {
        pending = frame;
        if (reduced) {
            pending = FRAME_COUNT;
            for (const auto& shot : SHOTS) {
                if (shot.start < frame) continue;
                pending = shot.start;
                frame = shot.still;
                break;
            }
        }
        if (pending >= FRAME_COUNT) return;
        const auto path = FileUtils::getInstance()->fullPathForFilename(
            "opening/reel-" + std::to_string(frame / REEL_SIZE) + ".zip");
        buffer->ready = false;
        // 工作线程只持有帧缓存，跳过和快速重播都不会回调已离场的节点。
        AsyncTaskPool::getInstance()->enqueue(AsyncTaskPool::TaskType::TASK_IO, [data = buffer, frame, path] {
            if (!data->decode(frame, path)) data->pixels.clear();
            data->ready = true;
        });
    }

    bool display() {
        auto& pixels = buffer->pixels;
        if (pixels.empty()) return false;
        if (picture) return picture->getTexture()->updateWithData(pixels.data(), 0, 0, WIDTH, HEIGHT);
        auto texture = new Texture2D();
        if (texture->initWithData(pixels.data(), pixels.size(), backend::PixelFormat::RGBA8888,
                                  WIDTH, HEIGHT, {WIDTH, HEIGHT}))
            picture = Sprite::createWithTexture(texture);
        texture->release();
        if (!picture) return false;
        picture->setPosition(960, 540);
        picture->setScale(1920 / picture->getContentSize().width);
        addChild(picture);
        return true;
    }

    const char* musicLabel() const { return sound::musicMuted() ? "声音   关" : "声音   开"; }

    ui::Button* control(float x, float width, const char* text) {
        auto item = ui::Button::create();
        item->ignoreContentAdaptWithSize(false);
        item->setContentSize({width, 112});
        item->setPosition({x, 66});
        item->setTitleFontName("Arial");
        item->setTitleFontSize(32);
        item->setTitleText(text);
        item->setTitleColor({255, 230, 184});
        item->setPressedActionEnabled(true);
        controls->addChild(item);
        return item;
    }

    void reveal() {
        idle = 0;
        controls->setVisible(true);
    }

    void pauseFilm() {
        paused = !paused;
        sound::pauseOpening(paused);
        toggle->setTitleText(paused ? "继续" : "暂停");
        reveal();
    }

    void readInstead() {
        auto read = reader;
        close();
        read();
    }

    void close() {
        if (auto prefs = UserDefault::getInstance()) {
            prefs->setBoolForKey("openingSeen", true);
            prefs->flush();
        }
        sound::playMusic(sound::MusicEnum::TITLE);
        removeFromParent();
    }
};
}  // namespace

void showOpening(cocos2d::Scene& scene, const std::function<void()>& read) {
    if (scene.getChildByName("opening")) return;
    auto film = Opening::create();
    if (!film) { read(); return; }
    film->reader = read;
    scene.addChild(film, 500);
}
