#include "view/Coop.h"
#include "components/AnimatedRoleSprite.h"
#include "components/CardButton.h"
#include "save/SaveData.h"
#include "view/SceneSwitch.h"
#include "view/SharedGame.h"
#include "view/Wiki.h"

namespace {
using namespace TOOLKITS;
using Style = ButtonStyleEnum;
using std::to_string;

constexpr std::array ROLES = {RoleIdEnum::DEEP_SEEK, RoleIdEnum::GPT, RoleIdEnum::CLAUDE};
constexpr std::array NAMES = {"DeepSeek", "ChatGPT", "Claude"};
constexpr std::array SEATS = {"房主", "队友"};

class DuoScene final : public Scene {
public:
    CREATE_FUNC(DuoScene);

    bool init() override {
        if (!Scene::init()) return false;
        setName("duo");
        auto shade = LayerGradient::create({4, 18, 49, 112}, {12, 27, 46, 72});
        addChild(shade);
        board = Node::create();
        board->setContentSize(getContentSize());
        addChild(board);
        addButton(*this, "退出双人局", {1750, 1028}, {268, 70}, [] {
            if (!lan::isPartnerInput()) Director::getInstance()->replaceScene(SceneSwitch::createScene());
        }, 28, Style::BACK);
        setOnEnterCallback([] { sound::playMusic(sound::MusicEnum::BATTLE); });
        return true;
    }

    void selectRoles(bool practice) {
        training = practice;
        setBackdrop("cg/approaching-the-limit-tower.png");
        board->removeAllChildren();
        addHeading(*board, practice ? "双人训练" : "双人远征", {960, 952});
        auto rule = practice ? "单场练习" : "十场远征，每章依次挑战普通、精英与首领，最后挑战限界塔";
        addLabel(*board, std::string(rule) + "  ·  独立于单人存档，退出不保留", 31,
                 {960, 835}, Color4B::WHITE, true);
        for (int seat : {0, 1}) {
            float x = 498 + seat * 924;
            auto panel = addPanel(*board, {x, 462}, {872, 656});
            addLabel(*panel, std::string(SEATS[seat]) + (seat ? "  /  右侧" : "  /  左侧"),
                     39, {436, 577}, ACCENT, true);
            auto hero = createRole(ROLES[roles[seat]]);
            divider(*panel, {436, 530}, 692);
            addArt(*panel, "ui/sky-window.png", {262, 396}, {310, 248});
            portrait(*panel, *hero, {262, 397}, 226);
            constexpr std::array traits = {"推演  ·  连续推理", "工具  ·  协同调用", "誓约  ·  防守反击"};
            addLabel(*panel, traits[roles[seat]], 32, {577, 429}, ACCENT, true);
            addLabel(*panel, "额度 " + to_string(hero->getMaxHealth()) + "    算力 " +
                     to_string(hero->asPlayer()->getMaxEnergy()), 27, {577, 359}, TEXT_COLOR, true);
            for (int i = 0; i < 3; ++i) {
                addButton(*panel, NAMES[i], {176.f + i * 260, 210}, {249, 78}, [this, seat, i] {
                    if (!owns(seat) || locked[seat]) return;
                    roles[seat] = i;
                    selectRoles(training);
                }, 30, roles[seat] == i ? Style::PRIMARY : Style::BACK);
            }
            addButton(*panel, locked[seat] ? "已准备 · 取消" : "确认准备", {436, 100}, {426, 82},
                [this, seat] {
                    if (!owns(seat)) return;
                    locked[seat] = !locked[seat];
                    if (!locked[0] || !locked[1]) return selectRoles(training);
                    for (int i : {0, 1}) runs[i] = SaveData::start(ROLES[roles[i]], Battle::makeRandomSeed());
                    startFight();
                });
        }
        addLabel(*board, "各自选角色并准备，两人就绪后自动开战。各用自己的手牌，任一人额度耗尽则本局结束。",
                 29, {960, 73}, Color4B::WHITE, true);
    }

private:
    Node* board = nullptr;
    Sprite* backdrop = nullptr;
    void setBackdrop(const char* art) {
        if (auto next = addBackground(*this, art)) {
            if (backdrop) backdrop->removeFromParent();
            backdrop = next;
        }
    }
    bool training = false;
    int stage = 0;
    int roles[2] = {0, 1};
    bool locked[2]{};
    SaveData runs[2];
    std::unique_ptr<Battle> leader;
    Battle* players[2]{};
    int selected[2] = {-1, -1};
    int targets[2] = {-1, -1};
    int handPage[2]{};

    static bool owns(int seat) { return seat == (lan::isPartnerInput() ? 1 : 0); }

    static void portrait(Node& parent, const BaseRole& role, Vec2 pos, float extent) {
        auto sprite = AnimatedRoleSprite::create(role.getSpritePath(), role.getAnimationFile());
        if (!sprite) return;
        const auto size = sprite->getTextureRect().size;
        sprite->setScale(extent / std::max(1.f, std::max(size.width, size.height)));
        const auto offset = sprite->getAnchorPointInPoints() - sprite->getOffsetPosition();
        sprite->setPosition(pos + Vec2(offset.x - size.width / 2, offset.y - size.height / 2) * sprite->getScale());
        auto shadow = DrawNode::create();
        shadow->drawSolidCircle({0, 0}, extent * .34f, 0, 44, 1, .14f, {.02f, .06f, .14f, .38f});
        shadow->setPosition(pos.x, pos.y - size.height * sprite->getScale() * .49f);
        parent.addChild(shadow);
        parent.addChild(sprite);
    }

    void startFight() {
        constexpr std::array arenas = {"backgrounds/prompt-gateway.png", "backgrounds/context-archive.png",
            "backgrounds/compute-furnace.png", "backgrounds/root-kernel.png"};
        setBackdrop(arenas[stage / 3]);
        auto& a = runs[0];
        auto& b = runs[1];
        EncounterDirector director(a.seed, stage / 3);
        auto encounter = training ? EncounterIdEnum::LONE_NIBBIT :
            stage == 9 || stage % 3 == 2 ? director.getBoss() :
            stage % 3 == 1 ? director.nextElite() : director.nextCombat();
        leader = std::make_unique<Battle>(encounter, a.deck, a.health, director.nextBattleSeed(), a.role, a.relics);
        players[0] = leader.get();
        players[1] = &leader->addPartner(b.role, b.deck, b.health, director.nextBattleSeed(), b.relics);
        for (int i : {0, 1}) {
            handPage[i] = 0;
            players[i]->applyModule(runs[i].modules);
            selected[i] = targets[i] = -1;
            locked[i] = false;
        }
        renderFight();
    }

    void play(int seat, int choice = -1) {
        auto& battle = *players[seat];
        if (battle.tryPlayCard(selected[seat], std::max(0, targets[seat]), choice))
            sound::play(sound::EffectEnum::CAST);
        selected[seat] = targets[seat] = -1;
        renderFight();
    }

    void select(int seat, int index) {
        if (!owns(seat)) return;
        auto& battle = *players[seat];
        if (!battle.canPlayCard(index)) return;
        selected[seat] = selected[seat] == index ? -1 : index;
        targets[seat] = -1;
        if (selected[seat] >= 0 && !battle.cardNeedsTarget(index) && !battle.getCardChoiceCount(index))
            return play(seat);
        renderFight();
    }

    void renderFight() {
        board->removeAllChildren();
        if (leader->isOver()) return finishFight();
        auto title = training ? std::string("双人训练") : "远征 " + to_string(stage + 1) + " / 10";
        addHeading(*board, title + "    ·    第 " + to_string(leader->getTurn()) + " 回合", {960, 948}, 760, 90);
        const float step = 1170.f / leader->getEnemyCount();
        for (int i = 0; i < leader->getEnemyCount(); ++i) {
            const auto& foe = leader->getEnemyAt(i);
            if (!foe.isAlive()) continue;
            const float x = 375 + (i + .5f) * step;
            portrait(*board, foe, {x, 737}, std::min(190.f, step - 12));
            if (wiki::showIntent()) {
                auto intent = Node::create();
                board->addChild(intent);
                intent->setPosition(x, 856);
                BATTLE_HUD::setIntent(*intent, leader->previewIntent(i));
            }
            auto chooseTarget = [this, i] {
                int seat = lan::isPartnerInput() ? 1 : 0;
                if (selected[seat] < 0 || !players[seat]->cardNeedsTarget(selected[seat])) return;
                targets[seat] = i;
                if (!players[seat]->getCardChoiceCount(selected[seat])) return play(seat);
                renderFight();
            };
            addButton(*board, foe.getName() + "  " + to_string(foe.getHealth()) +
                "  /  盾 " + to_string(foe.getBlock()), {x, 615}, {std::min(step - 10, 415.f), 67},
                chooseTarget, 27);
            auto area = ui::Layout::create();
            area->setTouchEnabled(true);
            area->setContentSize({step - 10, 252});
            area->setPosition({x - step / 2 + 5, 649});
            board->addChild(area);
            Node* tip = nullptr;
            if (wiki::showIntent()) {
                const auto first = leader->intentHint(i);
                const auto second = players[1]->intentHint(i);
                auto text = first == second ? first : "房主 · " + first + "\n队友 · " + second;
                tip = addPanel(*area, {step / 2 - 5, -85}, {652, 234});
                fittedLabel(*tip, foe.getName() + "  ·  本回合意图", 29, {326, 190}, {584, 46}, ACCENT);
                fittedLabel(*tip, text, 25, {326, 101}, {580, 144});
                tip->setVisible(false);
                area->setLocalZOrder(5);
                hover(*area, [tip] { tip->setVisible(true); }, [tip] { tip->setVisible(false); });
            }
            area->addClickEventListener([chooseTarget, tip](Ref*) {
                if (tip) {
                    tip->setVisible(true);
                    tip->stopAllActions();
                    tip->runAction(Sequence::create(DelayTime::create(4), Hide::create(), nullptr));
                }
                chooseTarget();
            });
            auto states = Node::create();
            states->setPosition(x, 560);
            board->addChild(states);
            BATTLE_HUD::setStates(*states, foe, step - 12);
        }
        for (int seat : {0, 1}) renderSeat(seat);
    }

    void renderSeat(int seat) {
        auto& battle = *players[seat];
        const auto& hero = battle.getPlayer();
        const float x = seat ? 1747 : 173;
        portrait(*board, hero, {x, 755}, 259);
        auto states = Node::create();
        states->setPosition(x, 590);
        board->addChild(states);
        BATTLE_HUD::setStates(*states, hero, 300, &battle);
        auto panel = addPanel(*board, {485.f + 950 * seat, 265}, {936, 506});
        if (!training) {
            auto bag = addButton(*board, "遗物 · " + to_string(battle.getRelics().owned.count()),
                {x, 939}, {210, 64}, [this, seat] {
                    if (owns(seat)) wiki::open(*this, players[seat]->getRelics(), true);
                }, 26, Style::BACK);
            bag->setLocalZOrder(2);
            auto relics = Node::create();
            relics->setPosition(seat ? 1030 : 60, 1034);
            board->addChild(relics, 8);
            wiki::fillRelicBar(*relics, battle.getRelics(), battle.getTurn());
        }
        fittedLabel(*panel, std::string(SEATS[seat]) + "  ·  " + NAMES[roles[seat]], 30,
                    {200, 455}, {278, 54}, ACCENT);
        const auto stat = [panel](float x, const char* icon, int value) {
            addArt(*panel, icon, {x, 455}, {42, 42});
            fittedLabel(*panel, to_string(value), 30, {x + 57, 455}, {72, 48});
        };
        stat(368, "hud/heart.png", hero.getHealth());
        stat(495, "hud/battle/defend.png", hero.getBlock());
        stat(622, "hud/battle/energy.png", hero.getEnergy());
        fittedLabel(*panel, std::string(battle.getResourceName()) + " " + to_string(battle.getResource()),
                    26, {801, 455}, {167, 54}, ACCENT);
        divider(*panel, {468, 412}, 794);
        const int n = static_cast<int>(battle.getHand().size());
        constexpr int PER_PAGE = 5;
        if (n <= PER_PAGE) handPage[seat] = 0;
        const int first = handPage[seat] * PER_PAGE;
        const int visible = std::min(PER_PAGE, n - first);
        for (int i = first; i < first + visible; ++i) {
            auto face = CardButton::create(getCard(battle.getHand()[i]), battle.canPlayCard(i), i,
                [this, seat, i](size_t, CardTypeEnum) { select(seat, i); }, battle.getCardCost(i),
                battle.describeHandCard(i));
            face->setScale(.79f);
            face->setPosition({468 + (i - first - (visible - 1) * .5f) * 163, selected[seat] == i ? 297.f : 278.f});
            face->setFocused(selected[seat] == i);
            panel->addChild(face);
        }
        int index = selected[seat];
        if (targets[seat] >= 0 && !battle.getEnemyAt(targets[seat]).isAlive()) targets[seat] = -1;
        if (index >= 0 && (!battle.cardNeedsTarget(index) || targets[seat] >= 0)) {
            auto choices = battle.getCardChoices(index, std::max(0, targets[seat]));
            const int columns = std::min(5, std::max(1, static_cast<int>(choices.size())));
            for (int i = 0; i < static_cast<int>(choices.size()); ++i)
                addButton(*panel, choices[i], {468 + (i % columns - (columns - 1) * .5f) * (842 / columns),
                    116.f - i / columns * 57}, {832.f / columns, 56}, [this, i, seat] {
                        if (owns(seat)) play(seat, i);
                    }, 24);
            return;
        }
        auto hint = battle.isReady() ? "已结束，等待另一位玩家" :
            index >= 0 ? "点敌人出牌，再点原牌取消" : "各自出牌，都结束后敌人行动";
        if (n > PER_PAGE && index < 0 && !battle.isReady()) {
            auto caption = handPage[seat] ? "前 5 张" : "另 " + to_string(n - PER_PAGE) + " 张";
            addButton(*panel, caption, {182, 89}, {235, 75}, [this, seat] {
                if (!owns(seat)) return;
                handPage[seat] = 1 - handPage[seat];
                renderFight();
            }, 27, Style::BACK);
            fittedLabel(*panel, "共 " + to_string(n) + " 张", 26, {425, 89}, {192, 58}, ACCENT);
        } else {
            fittedLabel(*panel, hint, 27, {296, 89}, {475, 66});
        }
        addButton(*panel, battle.isReady() ? "取消结束" : "结束回合", {716, 89}, {313, 78},
            [this, seat] {
                if (!owns(seat)) return;
                selected[seat] = targets[seat] = -1;
                players[seat]->endTurn();
                if (!players[seat]->isReady()) handPage[0] = handPage[1] = 0;
                renderFight();
            }, 30, battle.isReady() ? Style::BACK : Style::PRIMARY);
    }

    void finishFight() {
        if (leader->isDefeated() || training || stage == 9) {
            addPanel(*board, {960, 540}, {1170, 506});
            addHeading(*board, leader->isDefeated() ? "协作中断" : training ? "训练胜利" : "双人通关", {960, 722});
            addLabel(*board, "房主可重新选角，或点右上角退出双人局。", 32, {960, 545}, TEXT_COLOR, true);
            addButton(*board, "再来一局", {960, 401}, {380, 90}, [this] {
                if (!owns(0)) return;
                stage = 0;
                locked[0] = locked[1] = false;
                selectRoles(training);
            });
            return;
        }
        addHeading(*board, "胜利  ·  各自选取奖励", {960, 941}, 810);
        for (int seat : {0, 1}) {
            auto& run = runs[seat];
            auto panel = addPanel(*board, {490.f + seat * 940, 487}, {902, 713});
            addLabel(*panel, SEATS[seat], 36, {451, 630}, ACCENT, true);
            divider(*panel, {451, 583}, 754);
            if (locked[seat]) {
                addLabel(*panel, "已领取，等待另一位玩家", 32, {451, 355}, TEXT_COLOR, true);
                continue;
            }
            run.chapter = stage / 3;
            run.pendingFloor = stage;
            run.visited = {stage % 3 == 0 ? RoomKindEnum::COMBAT : stage % 3 == 1 ?
                           RoomKindEnum::ELITE : RoomKindEnum::BOSS};
            const auto cards = run.offers();
            const auto pool = run.relicOffers();
            // 远征没有商店，金币遗物只在单人旅程出现。
            const int relic = pool.front() == static_cast<int>(RelicIdEnum::WALLET) ? pool.at(1) : pool.front();
            if (stage % 3) addArt(*panel, wiki::relicIcon(relic), {101, 190}, {90, 90});
            auto choose = [this, seat, relic](int index) {
                if (!owns(seat) || locked[seat]) return;
                auto& run = runs[seat];
                if (index >= 0) run.deck.push_back(run.offers()[index]);
                run.health = players[seat]->getPlayer().getHealth();
                run.position = SavePositionEnum::BATTLE;
                run.rewardVictory();
                if (stage % 3) run.relics.owned.set(relic);
                if (stage % 3 == 2) run.health = run.maxHealth;
                locked[seat] = true;
                if (locked[0] && locked[1]) { ++stage; startFight(); }
                else { board->removeAllChildren(); finishFight(); }
            };
            for (int i = 0; i < 3; ++i) {
                auto face = CardButton::create(getCard(cards[i]), true, i,
                    [choose, i](size_t, CardTypeEnum) { choose(i); });
                face->setPosition({199.f + i * 252, 419});
                face->setScale(1.14f);
                panel->addChild(face);
            }
            auto reward = addLabel(*panel, stage % 3 ? std::string(RELICS[relic].name) + " · " + RELICS[relic].effect + "\n" + RELICS[relic].detail :
                "点选一张牌。双方确认后继续。", 24, {471, 190}, TEXT_COLOR, true);
            reward->setDimensions(657, 73);
            reward->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
            reward->setOverflow(Label::Overflow::SHRINK);
            addButton(*panel, "跳过选牌", {451, 96}, {339, 72}, [choose] { choose(-1); }, 29, Style::BACK);
        }
    }
};
}

cocos2d::Scene* createDuoScene(bool training) {
    auto scene = DuoScene::create();
    if (scene) scene->selectRoles(training);
    return scene;
}
