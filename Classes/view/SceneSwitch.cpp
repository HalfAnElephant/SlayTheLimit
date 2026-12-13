#include "view/SceneSwitch.h"

#include "components/AnimatedRoleSprite.h"
#include "components/ConfirmDialog.h"
#include "components/ToolKits.h"
#include "scenes/RouteMapScene.h"
#include "storage/SaveStore.h"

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
        auto emblem = addArt(*panel, emblems[i], {308, 232}, {57, 57});
        auto bio = addLabel(*panel, stories[i], 27, {250, 164}, SUBTLE, true);
        bio->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
        bio->setDimensions(458, 85);
        bio->setOverflow(Label::Overflow::SHRINK);
        hover(*emblem, [bio, detail=mechanics[i]] {
            bio->setString(detail);
            bio->setTextColor(ACCENT);
        }, [bio, text=stories[i]] {
            bio->setString(text);
            bio->setTextColor(SUBTLE);
        });
        hover(*panel, [panel] { panel->setScale(1.025f); }, [panel] { panel->setScale(1); });
        addButton(*panel, "开始旅程", {250, 78}, {366, 74}, [id] {
            auto run = SaveData::start(id, std::random_device{}());
            if (auto map = RouteMapScene::createRun(run))
                Director::getInstance()->replaceScene(map);
        });
    }
    const auto back = [] { Director::getInstance()->replaceScene(SceneSwitch::createScene()); };
    addButton(*scene, "返回标题", {960, 69}, {360, 72}, back, 30, ButtonStyleEnum::BACK);
    onEscape(*scene, back);
    fadeIn(scene);
    return scene;
}

void settings(Scene& scene) {
    auto overlay = addOverlay(scene);
    addPanel(*overlay, {960, 533}, {1160, 664});
    addHeading(*overlay, "设置与操作", {960, 865});
    constexpr std::array icons = {"hud/battle/map.png", "hud/battle/attack.png", "hud/battle/draw.png"};
    constexpr std::array tips = {
        "地图    滚轮或拖动浏览，悬停查看地点，点击高亮节点前进。",
        "战斗    点击手牌和目标。Esc 取消或暂停，E 结束回合。",
        "查看    M 路线，C 牌组，A 抽牌，D 弃牌，X 消耗，L 记录。"};
    for (int i = 0; i < 3; ++i) {
        const float y = 737 - 93 * i;
        addArt(*overlay, icons[i], {504, y}, {63, 63});
        addLabel(*overlay, tips[i], 30, {566, y}, TEXT_COLOR);
    }
    auto defaults = UserDefault::getInstance();
    if (defaults) {
        const auto caption = [defaults] {
            return defaults->getBoolForKey("reduceMotion", false)
                ? "面板动效    关" : "面板动效    开";
        };
        auto toggle = addButton(*overlay, caption(), {960, 417}, {530, 82}, [] {});
        toggle->addClickEventListener([defaults, caption, toggle](Ref*) {
            defaults->setBoolForKey("reduceMotion", !defaults->getBoolForKey("reduceMotion", false));
            defaults->flush();
            toggle->setTitleText(caption());
        });
    }
    const auto close = [overlay] { overlay->removeFromParent(); };
    addButton(*overlay, "返回", {960, 282}, {355, 77}, close, 32, ButtonStyleEnum::BACK);
    onEscape(*overlay, close);
}
}  // namespace

Scene* SceneSwitch::createScene() {
    auto scene = Scene::create();
    addBackground(*scene, "backgrounds/cover.png");
    addArt(*scene, "ui/title.png", {444, 817}, {695, 440});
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
        addLabel(*scene, hint, 26, {x, 566}, saved ? TEXT_COLOR : Color4B(169,68,25,255), true);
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
    decorate(addButton(*scene, "退出游戏", {x, 139}, size, [] { Director::getInstance()->end(); },
                       32, ButtonStyleEnum::BACK), "ui/exit.png");
    fadeIn(scene);
    return scene;
}
