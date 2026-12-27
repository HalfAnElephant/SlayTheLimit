#include "view/Wiki.h"
#include "view/Coop.h"
#include "components/ToolKits.h"
#include "components/CardButton.h"
#include "components/AnimatedRoleSprite.h"
#include "core/roles/enemies/Enemy.h"
#include "core/cards/Card.h"

namespace wiki {
using namespace TOOLKITS;
namespace {
constexpr std::array TABS = {"术语", "状态", "怪物", "通用牌", "DeepSeek", "GPT", "Claude", "遗物", "已持有"};
constexpr int ROWS = 6;
struct Entry {
    std::string name;
    std::string detail;
    const Card* card = nullptr;
    std::string icon;
};

std::vector<Entry> entries(int tab, RelicBag bag) {
    std::vector<Entry> result;
    if (tab == 0) return {
        {"额度", "受到未被缓存抵消的伤害时扣减。耗尽后旅程结束，热修复可恢复 12 额度。"},
        {"缓存", "优先抵挡攻击伤害，通常在下回合开始时清空。每个缓存模块在战斗开始时提供 3 缓存。"},
        {"算力", "打出手牌需要消耗算力。每回合开始时重置，剩余算力通常不会保留。"},
        {"意图", "敌人头顶显示本回合的行动预告。在设置或暂停菜单中切换。悬停或点敌人查看伤害、效果和机制。"},
        {"遗物", "宝箱、精英、章节首领和商店可获得。顶部图标金线表示本回合触发，数字为距触发的回合数。同名唯一，跨章保留。"},
        {"双人合作", "房主开始双人训练或远征，双方各选角色并准备。各自出牌，双方结束后敌人行动。"},
        {"消耗", "卡牌进入消耗堆，本场战斗中不会随弃牌堆重新洗回。"},
        {"保留", "回合结束时留在手中。手牌最多 10 张，超出上限的抽牌会进入弃牌堆。"},
        {"虚无", "回合结束时仍在手中的虚无牌会被消耗。"}
    };
    if (tab == 1) {
        for (int i = 0; i < static_cast<int>(BuffTypeEnum::COUNT); ++i) {
            const auto& info = getBuffInfo(static_cast<BuffTypeEnum>(i));
            result.push_back({info.name, info.description, nullptr,
                std::string("hud/battle/") + BATTLE_HUD::buffIcon(info.type) + ".png"});
        }
    } else if (tab == 2) {
        std::mt19937 random(0);
        for (int i = 0; i < getMonsterCount(); ++i) {
            const auto& info = getMonsterAt(i);
            auto role = createRole(toRoleId(info.id), random);
            std::string tier = info.minion ? "召唤物" : info.tier == MonsterTierEnum::BOSS ?
                "首领" : info.tier == MonsterTierEnum::ELITE ? "精英" : "普通";
            result.emplace_back(info.name, tier + "  ·  " + info.englishName + "  ·  初始额度示例 " +
                std::to_string(role->getMaxHealth()) + "  " + role->asEnemy()->describeMechanic(), nullptr, role->getSpritePath());
        }
    } else if (tab <= 6) {
        using Id = CardIdEnum;
        constexpr std::array first = {Id::SLIME, Id::TOKEN_THROW, Id::GPT_STRIKE, Id::CLAUDE_STRIKE};
        constexpr std::array end = {static_cast<int>(Id::SAFE_STEP) + 1, static_cast<int>(Id::DEEPSEEK_END),
                                    static_cast<int>(Id::GPT_END), static_cast<int>(Id::CLAUDE_END)};
        for (int i = static_cast<int>(first[tab-3]); i < end[tab-3]; ++i) {
            const auto& card = getCard(static_cast<Id>(i));
            result.emplace_back(card.name, (card.keywords.contains(CardKeywordEnum::UNPLAYABLE) ? std::string("不可打出") :
                std::to_string(card.cost) + " 算力") + "  ·  " + describeCard(card), &card);
        }
    } else {
        for (int i = 0; i < static_cast<int>(std::size(RELICS)); ++i)
            if (tab == 7 || bag.owned[i])
                result.emplace_back(RELICS[i].name, std::string(RELICS[i].effect) + "。 " +
                                    RELICS[i].detail, nullptr, relicIcon(i));
        if (result.empty()) result.emplace_back("尚无遗物", "打开旅程宝箱、战胜精英或章节首领，也可在商店购买。");
    }
    return result;
}

void showPage(Node& layer, RelicBag bag, int tab, int page) {
    layer.removeAllChildren();
    addBackground(layer, "backgrounds/context-archive.png");
    layer.addChild(LayerGradient::create({7, 14, 33, 69}, {7, 14, 33, 130}));
    addPanel(layer, {960, 531}, {1740, 906});
    addHeading(layer, "限界百科", {960, 968});
    for (int i = 0; i < static_cast<int>(TABS.size()); ++i)
        addButton(layer, TABS[i], {224.f + i * 184, 853}, {180, 72},
            [&layer, bag, i] { showPage(layer, bag, i, 0); }, 27,
            tab == i ? ButtonStyleEnum::PRIMARY : ButtonStyleEnum::BACK);
    divider(layer, {960, 797}, 1540);
    divider(layer, {960, 226}, 1540);
    const auto list = entries(tab, bag);
    const int count = static_cast<int>(list.size());
    for (int i = 0; i < ROWS && page * ROWS + i < count; ++i) {
        const auto& [name, detail, card, icon] = list[page * ROWS + i];
        if (card) {
            const float x = 258 + i % 3 * 542;
            const float y = 653 - i / 3 * 284;
            auto face = CardButton::create(*card, true, 0, {});
            face->setScale(.86f);
            face->setPosition({x, y});
            layer.addChild(face, 2);
            hover(*face, [face] { face->setFocused(true); }, [face] { face->setFocused(false); });
            auto title = addLabel(layer, name, 30, {x + 112, y + 87}, ACCENT);
            title->setDimensions(290, 46);
            title->setOverflow(Label::Overflow::SHRINK);
            auto body = addLabel(layer, detail, 26, {x + 112, y - 29}, TEXT_COLOR);
            body->setDimensions(309, 172);
            body->setOverflow(Label::Overflow::SHRINK);
            continue;
        }
        const float y = 752 - i * 94;
        // 巡检猛禽的旧立绘是一张文字资料卡，改用战斗图集。
        if (tab == 2 && getMonsterAt(page * ROWS + i).id == MonsterIdEnum::PATROL_RAPTOR) {
            auto role = createRole(toRoleId(MonsterIdEnum::PATROL_RAPTOR));
            if (auto sprite = AnimatedRoleSprite::create(icon, role->getAnimationFile())) {
                const auto rect = sprite->getTextureRect().size;
                const auto shift = sprite->getAnchorPointInPoints() - sprite->getOffsetPosition();
                sprite->setScale(74 / std::max(rect.width, rect.height));
                sprite->setPosition(Vec2(219, y) + (shift - Vec2(rect.width, rect.height) * .5f) * sprite->getScale());
                layer.addChild(sprite);
            }
        } else if (!icon.empty()) {
            addArt(layer, icon.c_str(), {219, y}, {74, 74});
        }
        fittedLabel(layer, name, 31, {394, y}, {258, 82}, ACCENT);
        if (i) {
            auto rule = DrawNode::create();
            rule->drawLine({188, y + 47}, {1732, y + 47}, {.58f, .42f, .23f, .44f});
            layer.addChild(rule);
        }
        auto body = addLabel(layer, detail, 27, {553, y}, TEXT_COLOR);
        body->setDimensions(1180, 86);
        body->setVerticalAlignment(TextVAlignment::CENTER);
        body->setOverflow(Label::Overflow::SHRINK);
    }
    if (page) addButton(layer, "上一页", {351, 163}, {300, 74},
        [&layer, bag, tab, page] { showPage(layer, bag, tab, page - 1); });
    if ((page + 1) * ROWS < count) addButton(layer, "下一页", {1569, 163}, {300, 74},
        [&layer, bag, tab, page] { showPage(layer, bag, tab, page + 1); });
    if (tab >= 3 && tab <= 6) addLabel(layer, "长按放大", 26, {1240, 163}, SUBTLE, true);
    addLabel(layer, std::to_string(page + 1) + " / " + std::to_string((count + ROWS - 1) / ROWS),
             29, {697, 163}, SUBTLE, true);
    addButton(layer, "返回", {960, 163}, {310, 74}, [&layer] { layer.removeFromParent(); },
              30, ButtonStyleEnum::BACK);
}
}

void open(Node& parent, RelicBag bag, bool inventory) {
    auto layer = addOverlay(parent, 210);
    blockGameShortcuts(*layer);
    showPage(*layer, bag, inventory ? 8 : 0, 0);
    onEscape(*layer, [layer] { layer->removeFromParent(); });
}

const char* relicIcon(int id) {
    constexpr std::array art = {
        "hud/relic/cell.png", "hud/relic/index.png", "hud/relic/shell.png",
        "hud/relic/amplifier.png", "hud/relic/lens.png", "hud/relic/filter.png",
        "hud/relic/spike.png", "hud/relic/clock.png", "hud/relic/buffer.png",
        "hud/relic/patch.png", "hud/relic/wallet.png", "hud/relic/prefetch.png"};
    static_assert(art.size() == std::size(RELICS));
    return art.at(id);
}

void fillRelicBar(Node& bar, RelicBag bag, int turn) {
    bar.removeAllChildren();
    if (bag.owned.none()) return;
    auto tip = addPanel(bar, {}, {640, 228});
    tip->setLocalZOrder(30);
    tip->setVisible(false);
    auto title = fittedLabel(*tip, "", 32, {320, 180}, {585, 46}, ACCENT);
    auto effect = fittedLabel(*tip, "", 29, {320, 125}, {580, 54});
    auto detail = fittedLabel(*tip, "", 25, {320, 65}, {560, 74}, SUBTLE);
    float x = 0;
    for (int id = 0; id < static_cast<int>(std::size(RELICS)); ++id) {
        if (!bag.owned[id]) continue;
        const auto& info = RELICS[id];
        const bool active = turn && info.triggersOn(turn);
        std::string status;
        if (turn) {
            if (active) status = "本回合已触发";
            else if (info.interval < 0) status = "胜利结算";
            else if (!info.interval) status = "开局已触发";
            else status = "第 " + std::to_string(turn + info.interval - turn % info.interval) + " 回合触发";
        }
        const float tipX = std::clamp(x, 330.f - bar.getPositionX(), 1590.f - bar.getPositionX());
        auto show = [=] {
            tip->stopAllActions();
            tip->setTag(id);
            tip->setPosition(tipX, -165);
            title->setString(std::string(info.name) + (status.empty() ? "" : "  ·  " + status));
            effect->setString(info.effect);
            detail->setString(info.detail);
            tip->setVisible(true);
        };
        auto icon = iconButton(bar, relicIcon(id), {x, 0}, 66, [=] {
            show();
            tip->runAction(Sequence::create(DelayTime::create(4), Hide::create(), nullptr));
        });
        hover(*icon, show, [tip, id] {
            if (tip->getTag() == id) tip->setVisible(false);
        });
        if (active) {
            auto light = DrawNode::create();
            light->drawSegment({x - 21, -33}, {x + 21, -33}, 2, {1, .81f, .32f, 1});
            bar.addChild(light);
            if (!reducedMotion())
                icon->runAction(Sequence::create(ScaleTo::create(.18f, 1.22f), ScaleTo::create(.32f, 1), nullptr));
        }
        if (turn && info.interval > 1 && !active)
            BATTLE_HUD::number(*icon, std::to_string(info.interval - turn % info.interval), 23,
                               Vec2(icon->getContentSize()) * .5f + Vec2(23, -19));
        x += 96;
    }
}

bool showIntent() {
    auto prefs = UserDefault::getInstance();
    return !prefs || prefs->getBoolForKey("showIntent", true);
}

void addIntentToggle(Node& parent, Vec2 position) {
    auto caption = [] { return showIntent() ? "敌人意图    开" : "敌人意图    关"; };
    auto button = addButton(parent, caption(), position, {452, 82}, [] {});
    button->addClickEventListener([button, caption](Ref*) {
        if (isCoopInput()) return;
        if (auto prefs = UserDefault::getInstance()) {
            prefs->setBoolForKey("showIntent", !showIntent());
            prefs->flush();
            button->setTitleText(caption());
        }
    });
}
}
