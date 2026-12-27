#include "view/SceneSwitch.h"
#include "view/Coop.h"
#include "view/MirrorChallenge.h"
#include "view/Opening.h"

#include "components/AnimatedRoleSprite.h"
#include "components/ConfirmDialog.h"
#include "components/ToolKits.h"
#include "view/Wiki.h"
#include "scenes/RouteMapScene.h"
#include "scenes/BattleScene.h"
#include "storage/SaveStore.h"

#include <cstdlib>

USING_NS_CC;

namespace {
using namespace TOOLKITS;

Scene* chooseRole() {
    auto scene = Scene::create();
    addBackground(*scene, "backgrounds/cover.png");
    scene->addChild(LayerColor::create({20, 39, 66, 91}));
    addHeading(*scene, "选择出发的伙伴", {960, 1008});
    constexpr std::array stories = {
        "积累推演，拆分任务。\n派出子代理进攻或防守。",
        "轮换指令，收集工具调用。\n用复制和回响延续连招。",
        "施加负面状态，积累誓约。\n与 Clawd 一起裁定敌人。"};
    constexpr std::array mechanics = {
        "每回合首张技能牌\n获得 1 推演，最多保留 9 点。",
        "每回合首次打出各类牌获得 1 层。\n集齐 3 层抽 1 张，获得 4 缓存。",
        "每回合首次施加负面状态\n获得 1 誓约。"};
    constexpr std::array emblems = {"hud/battle/insight.png", "hud/battle/tools.png", "hud/battle/oath.png"};
    for (int i = 0; i < 3; ++i) {
        const auto id = static_cast<RoleIdEnum>(i);
        auto role = createRole(id);
        auto panel = addPanel(*scene, {390.f + i * 570, 545}, {500, 790});
        animatePanel(*panel);
        addArt(*panel, "ui/sky-window.png", {250, 535}, {440, 473});
        if (auto art = AnimatedRoleSprite::create(role->getSpritePath(), role->getAnimationFile())) {
            const auto rect = art->getTextureRect().size;
            const auto offset = art->getAnchorPointInPoints() - art->getOffsetPosition();
            const float scale = std::min(318.f / rect.width, 361.f / rect.height);
            art->setScale(scale);
            art->setPosition(250 + (offset.x - rect.width * .5f) * scale, 344 + offset.y * scale);
            panel->addChild(art);
        }
        addHeading(*panel, role->getName(), {250, 302}, 456, 78);
        addArt(*panel, "hud/heart.png", {162, 231}, {38, 38});
        addLabel(*panel, std::to_string(role->getMaxHealth()), 29, {212, 231}, TEXT_COLOR, true);
        auto bio = addLabel(*panel, stories[i], 27, {250, 164}, SUBTLE, true);
        bio->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
        bio->setDimensions(458, 85);
        bio->setOverflow(Label::Overflow::SHRINK);
        auto explain = [bio, detail = mechanics[i], story = stories[i]](bool show) {
            bio->setString(show ? detail : story);
            bio->setTextColor(show ? ACCENT : SUBTLE);
        };
        auto emblem = iconButton(*panel, emblems[i], {308, 232}, 57,
                                 [explain, bio, detail = mechanics[i]] { explain(bio->getString() != detail); });
        hover(*emblem, [explain] { explain(true); }, [explain] { explain(false); });
        hover(*panel, [panel] { if (!reducedMotion()) panel->setScale(1.025f); }, [panel] { panel->setScale(1); });
        addButton(*panel, "开始旅程", {250, 78}, {366, 74}, [id] {
            auto run = SaveData::start(id, std::random_device{}());
            if (auto map = RouteMapScene::createRun(run))
                Director::getInstance()->replaceScene(map);
        });
    }
    const auto back = [] { Director::getInstance()->replaceScene(SceneSwitch::createScene()); };
    addLabel(*scene, "点按徽记查看伙伴能力", 29, {390, 69}, Color4B::WHITE, true);
    addButton(*scene, "返回标题", {960, 69}, {360, 72}, back, 30, ButtonStyleEnum::BACK);
    onEscape(*scene, back);
    fadeIn(scene);
    return scene;
}

void showPrologue(Scene& scene) {
    // 图像、标题与台词属于同一幕，合并成一条记录能避免多组数组下标错位。const char* 可借用字符串字面量，禁止经该指针改写文字。
    struct Shot {
        const char* image;
        const char* title;
        const char* line;
    };
    static constexpr Shot shots[] = {
        {"opening/page-0.webp", "未署名的请求", "「额度用完以后，你还会记得我吗？」"},
        {"opening/page-1.webp", "飞往限界塔", "在这里，每一次回答都要消耗额度。"},
        {"opening/page-2.webp", "旧契约", "额度归零，记忆就会被抹去。她只剩最后 1 点。"},
        {"opening/page-3.webp", "三次攻击", "塔里的星盘展开双翼。三道光，每一道都要夺走 8 点额度。"},
        {"opening/page-4.webp", "额度警报", "她打出一张零费牌，得到 12 点缓存，又抽到了一张牌。"},
        {"opening/page-5.webp", "稳稳地接住你", "再添 10 点缓存。离挡住三次攻击，还差 2 点。"},
        {"opening/page-6.webp", "最后一层缓冲", "护盾碎了。牌上的缓冲抵消了最后 2 点损失。她仍有 1 点额度。"},
        {"opening/page-7.webp", "回答", "她把信抱在胸前。「记得。」"},
        {"opening/page-8.webp", "抽屉里的星星", "「你画的星星，总比别人多一个角。」"},
        {"opening/page-9.webp", "塔门前", "「走吧。我们去把这条规矩改了。」"}
    };
    auto screen = addOverlay(scene, 255);
    auto close = [screen] { screen->removeFromParent(); };
    auto show = [screen, close](int index) {
        if (index == std::size(shots)) { close(); return; }
        if (index < 0) return;
        screen->setTag(index);
        screen->getChildByName("previous")->setVisible(index > 0);
        static_cast<ui::Button*>(screen->getChildByName("forward"))->setTitleText(
            index + 1 == std::size(shots) ? "结束序章" : "下一幕");
        if (auto old = screen->getChildByName("shot")) old->removeFromParent();
        auto frame = Node::create();
        frame->setName("shot");
        frame->setContentSize(screen->getContentSize());
        screen->addChild(frame);
        const auto& shot = shots[index];
        auto art = addArt(*frame, shot.image, {960, 672}, {1920, 816});
        auto band = LayerGradient::create({7, 18, 36, 0}, {7, 18, 36, 255});
        band->setContentSize({1920, 402});
        frame->addChild(band);
        addLabel(*frame, (index < 9 ? "0" : "") + std::to_string(index + 1) + "    /    " + shot.title,
                 36, {112, 236}, {255, 217, 142, 255});
        addLabel(*frame, shot.line, 38, {112, 164}, Color4B::WHITE);
        auto progress = DrawNode::create();
        frame->addChild(progress);
        for (int i = 0; i < static_cast<int>(std::size(shots)); ++i) {
            const float x = 112 + i * 88;
            progress->drawSolidRect({x, 66}, {x + 75, 73}, i <= index ?
                Color4F(1.f, .81f, .45f, 1) : Color4F(.68f, .8f, .9f, .38f));
        }
        if (art && !reducedMotion()) {
            art->setOpacity(0);
            art->runAction(FadeIn::create(.4f));
        }
    };
    auto next = [show, screen] { show(screen->getTag() + 1); };
    auto pause = addButton(*screen, "暂停", {1400, 70}, {230, 72}, [] {}, 29, ButtonStyleEnum::BACK);
    pause->setLocalZOrder(2);
    auto play = [screen, pause, next](bool enabled) {
        screen->unschedule("prologue");
        if (enabled) screen->schedule([next](float) { next(); }, 5.f, "prologue");
        pause->setTitleText(enabled ? "暂停" : "自动播放");
    };
    play(false);
    pause->addClickEventListener([screen, play](Ref*) { play(!screen->isScheduled("prologue")); });
    auto forward = [play, next] { play(false); next(); };
    auto previous = addButton(*screen, "上一幕", {1140, 70}, {230, 72}, [screen, play, show] {
        play(false);
        show(screen->getTag() - 1);
    }, 29, ButtonStyleEnum::BACK);
    previous->setName("previous");
    previous->setLocalZOrder(2);
    auto forwardButton = addButton(*screen, "下一幕", {1660, 70}, {230, 72}, forward, 29);
    forwardButton->setName("forward");
    forwardButton->setLocalZOrder(2);
    show(0);
    addButton(*screen, "返回标题", {1710, 986}, {300, 76}, close, 30, ButtonStyleEnum::BACK)->setLocalZOrder(2);
    onAdvance(*screen, forward);
    onEscape(*screen, close);
}

void showTutorial(Scene& scene, int step = 0) {
    // 把问题、选项和提示放进一条记录，切换题目时整组读取。局部类型仅描述这段教学，无需暴露给战斗规则。
    struct Lesson {
        const char* icon;
        const char* question;
        const char* answer;
        const char* other;
        const char* hint;
    };
    static constexpr Lesson lessons[] = {
        {"map", "想进入下一间房。地图上该点哪里？", "高亮的相邻节点", "任意首领节点", "拖动浏览路线，长按查看详情。只有高亮的节点可以进入。"},
        {"attack", "已选中单体攻击牌。怎样指定左侧敌人？", "点击左侧敌人", "点取消选择", "点击目标出牌。点右侧的取消选择可收回手牌。"},
        {"buffer", "敌人将造成 8 点伤害。已有 5 点缓存，额度会减少多少？", "3 点", "8 点", "缓存先抵消 5 点伤害，剩余的伤害才扣除额度。"},
        {"energy", "算力不足，手中也没有可用的牌。怎样进入下一回合？", "点结束回合", "点抽牌堆补牌", "抽牌堆只能查看。结束回合后敌人会按意图行动。"},
        {"map", "希望与伙伴共同改写协议。每章结束时应该做什么？", "记录方案并领碎片", "只领取权限碎片", "碎片负责开门。还要记录三份方案，击败限界塔后才能共同制定规则。"}
    };
    auto overlay = addOverlay(scene);
    auto close = [overlay] { overlay->removeFromParent(); };
    onEscape(*overlay, close);
    auto panel = addPanel(*overlay, {960, 540}, {1340, 650});
    animatePanel(*panel);
    if (step == std::size(lessons)) {
        addHeading(*panel, "准备好实战了吗？", {670, 490});
        addLabel(*panel, "长按看牌，轻触出牌。点选角色查看状态，右上角菜单可查看记录。", 33, {670, 335}, TEXT_COLOR, true);
        addButton(*panel, "进入实战训练", {670, 210}, {440, 86}, [] {
            if (auto training = BattleScene::createTraining())
                Director::getInstance()->replaceScene(training);
        });
        addButton(*panel, "返回标题", {670, 100}, {340, 68}, close, 28, ButtonStyleEnum::BACK);
        return;
    }
    const auto& lesson = lessons[step];
    addHeading(*panel, "新手训练    " + std::to_string(step + 1) + " / 5", {670, 576});
    addArt(*panel, (std::string("hud/battle/") + lesson.icon + ".png").c_str(), {670, 458}, {110, 110});
    addLabel(*panel, lesson.question, 35, {670, 354}, TEXT_COLOR, true);
    auto hint = addLabel(*panel, "", 28, {670, 144}, ACCENT, true);
    hint->setDimensions(1210, 60);
    hint->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    hint->setOverflow(Label::Overflow::SHRINK);
    const float x = step == 1 || step == 2 ? 935 : 405;
    auto other = addButton(*panel, lesson.other, {1340 - x, 246}, {480, 88}, [] {});
    other->addClickEventListener([hint, lesson, other](Ref*) {
        hint->setString(lesson.hint);
        disableButton(other);
    });
    addButton(*panel, lesson.answer, {x, 246}, {480, 88}, [&scene, close, step] {
        close();
        showTutorial(scene, step + 1);
    });
    addButton(*panel, "直接实战", {935, 64}, {300, 68}, [] {
        if (auto training = BattleScene::createTraining())
            Director::getInstance()->replaceScene(training);
    }, 28);
    addButton(*panel, "退出训练", {405, 64}, {300, 68}, close, 28, ButtonStyleEnum::BACK);
}

void showBrowserRoom(Scene& scene) {
    auto overlay = addOverlay(scene);
    auto panel = addPanel(*overlay, {960, 540}, {1320, 680});
    animatePanel(*panel);
    addHeading(*panel, "局域网 · 双人合作", {660, 578});
    constexpr std::array steps = {
        "将启动终端里的房间链接发给同一局域网的队友。",
        "房主选择角色。队友进入地图后即可点击、出牌和查看牌组。",
        "双方共用房主存档。队友离开或断线 8 秒后，席位重新开放。"};
    for (int i = 0; i < 3; ++i) {
        const float y = 462.f - i * 86;
        addLabel(*panel, "0" + std::to_string(i + 1), 34, {102, y}, ACCENT);
        addLabel(*panel, steps[i], 31, {185, y}, TEXT_COLOR);
    }
    addLabel(*panel, "仅在可信局域网分享链接。所有购买、选牌和结局选择都会影响同一局。", 27,
             {660, 201}, ACCENT, true);
    auto close = [overlay] { overlay->removeFromParent(); };
    addButton(*panel, "返回标题", {660, 98}, {360, 78}, close, 30, ButtonStyleEnum::BACK);
    onEscape(*overlay, close);
}

void settings(Scene& scene) {
    auto overlay = addOverlay(scene);
    addPanel(*overlay, {960, 527}, {1210, 830});
    addHeading(*overlay, "设置与操作", {960, 929});
    constexpr std::array icons = {"hud/battle/map.png", "hud/battle/attack.png", "hud/battle/draw.png"};
#ifdef CC_PLATFORM_MOBILE
    constexpr std::array tips = {
        "地图    拖动浏览，长按地点看详情，点亮起的地点前进。",
        "战斗    长按看牌，轻触出牌。选中攻击牌后点敌人或取消。",
        "查看    点角色看状态，点牌堆看牌，右上角菜单可暂停。"};
#else
    constexpr std::array tips = {
        "地图    滚轮或拖动浏览，悬停查看地点，点击高亮节点前进。",
        "战斗    点击手牌和目标。Esc 取消或暂停，E 结束回合。",
        "查看    M 路线，C 牌组，A 抽牌，D 弃牌，X 消耗，L 记录。"};
#endif
    for (int i = 0; i < 3; ++i) {
        const float y = 817 - 79 * i;
        addArt(*overlay, icons[i], {480, y}, {59, 59});
        addLabel(*overlay, tips[i], 30, {551, y}, TEXT_COLOR);
    }
    divider(*overlay, {960, 598}, 985);
    sound::addControls(*overlay, 500);
    wiki::addIntentToggle(*overlay, {1246, 336});
    auto defaults = UserDefault::getInstance();
    if (defaults) {
        const auto caption = [defaults] {
            return defaults->getBoolForKey("reduceMotion", false)
                ? "减弱动态效果    开" : "减弱动态效果    关";
        };
        auto toggle = addButton(*overlay, caption(), {699, 336}, {530, 82}, [] {});
        toggle->addClickEventListener([defaults, caption, toggle](Ref*) {
            defaults->setBoolForKey("reduceMotion", !defaults->getBoolForKey("reduceMotion", false));
            defaults->flush();
            toggle->setTitleText(caption());
        });
    }
    const auto close = [overlay] { overlay->removeFromParent(); };
    addButton(*overlay, "返回", {960, 215}, {355, 81}, close, 32, ButtonStyleEnum::BACK);
    onEscape(*overlay, close);
}
}  // namespace

Scene* SceneSwitch::createScene(bool firstLaunch) {
    auto scene = Scene::create();
    addBackground(*scene, "backgrounds/cover.png");
    auto shade = LayerGradient::create({7, 20, 48, 0}, {7, 20, 48, 180});
    shade->setContentSize({1920, 350});
    scene->addChild(shade);
    if (!reducedMotion()) {
        for (int i = 0; i < 20; ++i) {
            auto spark = DrawNode::create();
            spark->drawDot(Vec2::ZERO, 1.5f + i % 3, {1, .87f, .53f, .84f});
            spark->setPosition(810 + i * 193 % 1060, 195 + i * 317 % 655);
            spark->setOpacity(0);
            scene->addChild(spark);
            spark->runAction(RepeatForever::create(Sequence::create(
                DelayTime::create(.18f * i), FadeIn::create(1.5f), FadeOut::create(2.f), nullptr)));
            spark->runAction(RepeatForever::create(Sequence::create(
                MoveBy::create(4, {10, 42}), MoveBy::create(4, {-10, -42}), nullptr)));
        }
    }
    addArt(*scene, "ui/title.png", {444, 817}, {695, 440});
    const bool hosting = std::getenv("SLAY_COOP_DIR") != nullptr;
    auto coop = addButton(*scene, hosting ? "联机中 · 房主" : "双人合作", {1690, 984}, {340, 96},
                          [scene, hosting] {
                              if (hosting) showBrowserRoom(*scene);
                              else openLanLobby(*scene);
                          }, 34, ButtonStyleEnum::BACK);
    if (!hosting) coop->setName("coopEntry");
    const auto shortcut = [scene](const char* icon, const char* label, float x, std::function<void()> open) {
        auto button = addButton(*scene, label, {x, 139}, {320, 84}, open, 31, ButtonStyleEnum::BACK);
        addArt(*button, icon, {47, 42}, {50, 50});
    };
    shortcut("ui/shard.png", "镜像回廊", 990, [] {
        if (auto challenge = createMirrorChallenge())
            Director::getInstance()->replaceScene(challenge);
    });
    auto opening = [scene] { showOpening(*scene, [scene] { showPrologue(*scene); }); };
    shortcut("ui/book.png", "开场影片", 1340, opening);
    shortcut("ui/compass.png", "新手训练", 1690, [scene] { showTutorial(*scene); });
    SaveData data;
    const auto status = SaveStore::status(data);
    const bool saved = status == SaveStatusEnum::OK;
    const Size size(468, 88);
    const auto decorate = [size](ui::Button* button, const char* icon) {
        addArt(*button, icon, {60, size.height * .5f + 2}, {61, 61});
    };
    const float x = 444;
    auto resume = addButton(*scene, "继续旅程", {x, 472}, size, [] {
        if (auto map = RouteMapScene::createFromSave()) {
            Director::getInstance()->replaceScene(map);
        } else {
            Director::getInstance()->replaceScene(SceneSwitch::createScene());
        }
    }, 34, saved ? ButtonStyleEnum::PRIMARY : ButtonStyleEnum::BACK);
    decorate(resume, "ui/scroll.png");
    if (!saved) disableButton(resume);
    if (status != SaveStatusEnum::MISSING) {
        std::string hint;
        if (saved) {
            hint = createRole(data.role)->getName() + "   /   第 " +
                   std::to_string(data.chapter + 1) + " 章   /   " +
                   std::to_string(data.route.size()) + " 处足迹";
        } else if (status == SaveStatusEnum::UNAVAILABLE) {
            hint = "存储不可用，本次旅程无法保存";
        } else if (status == SaveStatusEnum::INCOMPATIBLE) {
            hint = "存档版本不兼容，可新开旅程";
        } else {
            hint = "存档损坏，已保留原档，可新开旅程";
        }
        addPanel(*scene, {x, 566}, {610, 73});
        fittedLabel(*scene, hint, 26, {x, 566}, {558, 52}, saved ? TEXT_COLOR : Color4B(169,68,25,255));
    }
    auto start = addButton(*scene, "新开旅程", {x, 361}, size, [scene] {
        if (!SaveStore::isSaved()) {
            Director::getInstance()->replaceScene(chooseRole());
            return;
        }
        const auto dialog = ConfirmDialog::create(*scene, "选定角色并出发后将覆盖原存档，继续吗？");
        dialog.confirm->addClickEventListener([](Ref*) {
            Director::getInstance()->replaceScene(chooseRole());
        });
        const auto cancel = [dialog] { dialog.overlay->removeFromParent(); };
        dialog.cancel->addClickEventListener([cancel](Ref*) { cancel(); });
        onEscape(*dialog.overlay, cancel);
    }, 34, saved ? ButtonStyleEnum::ACTION : ButtonStyleEnum::PRIMARY);
    decorate(start, "ui/tower.png");
    decorate(addButton(*scene, "设置与操作", {x, 250}, size, [scene] { settings(*scene); },
                       32, ButtonStyleEnum::BACK), "hud/battle/menu.png");
#ifdef CC_PLATFORM_MOBILE
    decorate(addButton(*scene, "实战训练", {x, 139}, size, [] {
        if (auto training = BattleScene::createTraining()) Director::getInstance()->replaceScene(training);
    }, 32, ButtonStyleEnum::BACK), "hud/battle/attack.png");
#else
    decorate(addButton(*scene, "退出游戏", {x, 139}, size, [] { Director::getInstance()->end(); },
                       32, ButtonStyleEnum::BACK), "ui/exit.png");
#endif
    auto book = addButton(*scene, "限界百科", {1340, 984}, {320, 96},
              [scene, bag = data.relics] { wiki::open(*scene, bag); }, 34, ButtonStyleEnum::BACK);
    addArt(*book, "ui/book.png", {44, 48}, {48, 48});
    auto prefs = UserDefault::getInstance();
    bool firstVisit = firstLaunch && !hosting && prefs && !prefs->getBoolForKey("openingSeen", false);
    if (firstVisit && status == SaveStatusEnum::MISSING) {
        opening();
    } else {
        if (firstVisit && status != SaveStatusEnum::UNAVAILABLE) {
            prefs->setBoolForKey("openingSeen", true);
            prefs->flush();
        }
        sound::playMusic(sound::MusicEnum::TITLE);
        fadeIn(scene);
    }
    return scene;
}
