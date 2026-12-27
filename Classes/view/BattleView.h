#pragma once

#include "cocos2d.h"
#include "components/AnimatedRoleSprite.h"
#include "components/BattleHand.h"
#include "components/BattleHud.h"
#include "components/BattleTopbar.h"
#include "components/EndTurnButton.h"
#include "components/HpBar.h"
#include "components/ToolKits.h"
#include "view/Wiki.h"
#include "core/battle/Battle.h"
#include "ui/CocosGUI.h"

#include <algorithm>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// 继承 Node 便于把手牌、角色和提示作为整体挂到战斗场景。create 接收 Battle&，点击需要调用改变战斗的操作，因此这里不能只接收 const Battle&。
// 视图借用战斗对象，持有者应让它活到交互结束。回调把结束与状态变化交给外层，视图不用了解地图存档位置。
// 规则可以一次结算多次攻击，动画却要分步播放。下面几个嵌套类把节点、数值变化和播放进度分别保存。
class BattleView : public cocos2d::Node {
   public:
    static BattleView* create(
        Battle& battle, const cocos2d::Size& size, const char* backgroundFile,
        int credits = 0,
        const std::function<void(bool, int)>& onBattleFinished = {},
        const std::function<void(int)>& showMap = {},
        const std::function<void(const std::string&)>& onStateChanged = {},
        int hotfixes = 0, const std::function<void()>& onHotfix = {}, int modules = 0) {
        std::unique_ptr<BattleView> view(new BattleView);
        if (!view->initialize(battle,size,backgroundFile,credits,onBattleFinished,
                              showMap,onStateChanged,hotfixes,onHotfix,modules)) return nullptr;
        view->autorelease();
        return view.release();
    }

    void setTraining(bool value) { training = value; }

    void setReturnToTitle(std::function<void()> action) { returnToTitle=std::move(action); }

   private:
    using Playback = AnimatedRoleSprite::PlaybackModeEnum;
    // 将一个敌人的精灵、意图、血条和命中区成组索引。它是节点的索引表，节点仍由场景树管理，替换敌人时要同步更新这些指针。
    class EnemyWidget {
       public:
        AnimatedRoleSprite* sprite = nullptr;
        cocos2d::Node* intent = nullptr;
        cocos2d::Node* state = nullptr;
        HpBar* hp = nullptr;
        cocos2d::DrawNode* marker = nullptr;
        cocos2d::ui::Layout* hit = nullptr;
        cocos2d::DrawNode* shadow = nullptr;
        float groundY = 0;
        bool died = false;
    };
    // 一次受击既要显示损失又要更新剩余量，分开保存生命和格挡可表达伤害完全被挡住的情况。target 只负责定位画面中的对象。
    class Reaction {
       public:
        AnimatedRoleSprite* target = nullptr;
        int healthAfter = 0;
        int blockAfter = 0;
        int healthLost = 0;
        int blockLost = 0;
    };
    // 一名行动者可能同时影响多个目标，因此一次动作组合多条 Reaction。impactStarted 记录命中阶段，避免把起手和命中当成两次结算。
    class BattleAnimation {
       public:
        AnimatedRoleSprite* actor = nullptr;
        std::string action;
        std::vector<Reaction> reactions;
        bool projectile = false;
        bool impactStarted = false;
        EnemyActionReceipt selfLoss;
    };

    BattleTopBar* topBar = nullptr;
    AnimatedRoleSprite* roleSprite = nullptr;
    HpBar* playerHp = nullptr;
    cocos2d::Label* energy = nullptr;
    cocos2d::Label* actionHint = nullptr;
    cocos2d::Node* playerStates = nullptr;
    cocos2d::DrawNode* aim = nullptr;
    cocos2d::Label* drawCount = nullptr;
    cocos2d::Label* discardCount = nullptr;
    cocos2d::Label* exhaustCount = nullptr;
    cocos2d::Label* hotfixLabel = nullptr;
    std::function<void()> returnToTitle;
    cocos2d::Node* relicBar = nullptr;
    int relicTurn = 0;
    cocos2d::Label* tooltipName = nullptr;
    cocos2d::Label* tooltip = nullptr;
    cocos2d::Node* tooltipPanel = nullptr;
    cocos2d::ui::Scale9Sprite* tooltipPaper = nullptr;
    cocos2d::Node* hintOwner = nullptr;
    EndTurnButton* endTurnButton = nullptr;
    BattleHand* hand = nullptr;
    cocos2d::ui::Button* hotfixButton = nullptr;
    cocos2d::ui::Button* drawButton = nullptr;
    cocos2d::ui::Button* discardButton = nullptr;
    cocos2d::ui::Button* exhaustButton = nullptr;
    cocos2d::ui::Layout* overlay = nullptr;
    std::vector<EnemyWidget> enemies;
    std::deque<BattleAnimation> animations;
    int unfinishedActions = 0;
    int enemyGeneration = -1;
    int selectedTarget = 0;
    int pendingCard = -1;
    int hotfixCount = 0;
    bool training = false;
    bool resultAvailable = false;
    bool endingTurn = false;
    bool playerDied = false;
    std::function<void(bool,int)> onFinished;
    std::function<void(const std::string&)> onChanged;
    std::function<void()> onHotfixUsed;

    cocos2d::Label* label(const std::string& text, float size,
                          cocos2d::Vec2 position, float width = 0,
                          cocos2d::Color4B color = TOOLKITS::TEXT_COLOR) {
        auto result = TOOLKITS::addLabel(*this,text,size,position,color,true);
        if (width > 0) {
            result->setDimensions(width,0);
            result->setAlignment(cocos2d::TextHAlignment::CENTER);
        }

        return result;
    }

    void dismissHint(cocos2d::Node* owner = nullptr) {
        if (owner && owner != hintOwner) return;
        hintOwner = nullptr;
        tooltipPanel->setVisible(false);
    }

    void hint(cocos2d::Node* owner, const std::string& value, cocos2d::Vec2 center, float width = 530) {
        hintOwner = owner;
        if (!idle() || value.empty()) return;
        const auto split = value.find('\n');
        tooltipName->setTextColor(TOOLKITS::ACCENT);
        tooltipName->setString(value.substr(0, split));
        tooltip->setString(split == std::string::npos ? "" : value.substr(split + 1));
        tooltip->setDimensions(width - 74, 0);
        const bool nameOnly = split == std::string::npos;
        tooltip->setVisible(!nameOnly);
        const float height = nameOnly ? 86.f : std::min(510.f, 108.f + tooltip->getContentSize().height);
        tooltipPanel->setContentSize({width, height});
        TOOLKITS::sizeFrame(*tooltipPaper, tooltipPanel->getContentSize(), .56f);
        tooltipName->setPosition(width * .5f, height - 43);
        tooltip->setDimensions(width - 74, std::max(0.f, height - 105));
        tooltip->setPosition(width * .5f, (height - 105) * .5f + 28);
        center.x = std::clamp(center.x, width * .5f + 15, getContentSize().width - width * .5f - 15);
        center.y = std::clamp(center.y, height * .5f + 12, getContentSize().height - height * .5f - 78);
        tooltipPanel->setPosition(center);
        tooltipPanel->setVisible(true);
    }

    // 图标离开后立即收起提示，屏幕中部留给角色和投射物。
    void describe(cocos2d::Node* icon, std::function<std::string()> text,
                  cocos2d::Vec2 center) {
        TOOLKITS::hover(*icon,[this,icon,text,center] {
            if (!idle() || pendingCard>=0) return;
            icon->stopActionByTag(162);
            auto pop=cocos2d::EaseSineOut::create(cocos2d::ScaleTo::create(.11f,1.12f));
            pop->setTag(162);
            icon->runAction(pop);
            hint(icon,text(),center);
        },[this,icon] {
            icon->stopActionByTag(162);
            icon->setScale(1);
            dismissHint(icon);
        });
    }

    void hideTouchHint() {
        unschedule("hideTouchHint");
        scheduleOnce([this, owner = hintOwner](float) { dismissHint(owner); }, 3.5f, "hideTouchHint");
    }

    static std::string statuses(const BaseRole& role) {
        std::string description;
        for (const auto& buff:role.getBuffs()) {
            if (!role.hasBuff(buff.getType())) continue;
            const auto& info=getBuffInfo(buff.getType());
            description += "\n" + std::string(info.name) + " " + std::to_string(buff.getStacks()) +
                (info.decays?" 回合":" 层") + " · " + Battle::buffEffect(info, buff.getStacks());
        }
        return description;
    }

    cocos2d::DrawNode* groundShadow(float x, float width) {
        using namespace cocos2d;
        auto shadow=DrawNode::create();
        shadow->setPosition({x,431});
        for (int i=0;i<14;++i)
            shadow->drawSolidCircle({},width*(.50f-.023f*i),0,48,1,.128f,
                                    Color4F(.015f,.025f,.06f,.039f));
        addChild(shadow,1);
        return shadow;
    }

    void drawAim(cocos2d::Vec2 end) {
        using namespace cocos2d;
        aim->clear();
        if (pendingCard<0 || !idle()) return;
        const auto start=hand->cardPosition(pendingCard)+Vec2(0,120);
        const auto control=(start+end)*.5f+Vec2(0,135);
        const float distance=end.distance(start);
        if (distance<70) return;
        const int dots=std::clamp(static_cast<int>(distance/28),4,38);
        for (int i=1;i<dots;++i) {
            const float t=static_cast<float>(i)/dots;
            const Vec2 point=start*((1-t)*(1-t))+control*(2*t*(1-t))+end*(t*t);
            aim->drawSolidCircle(point,5+3*t,0,14,Color4F(.12f,.08f,.09f,.86f));
            aim->drawSolidCircle(point,3+3*t,0,14,Color4F(1,.89f,.37f,1));
        }
        const auto direction=(end-control).getNormalized();
        const auto side=direction.getPerp()*16;
        const Vec2 arrow[]={end,end-direction*34+side,end-direction*34-side};
        aim->drawPolygon(arrow,3,Color4F(1,.85f,.24f,1),2,Color4F(.16f,.1f,.08f,1));
    }

    bool idle() const { return animations.empty() && !overlay; }

    void persist(Battle& battle) {
        if (onChanged) onChanged(battle.snapshot());
    }

    bool initialize(Battle& battle, const cocos2d::Size& size,
                    const char* backgroundFile, int credits,
                    const std::function<void(bool,int)>& finished,
                    const std::function<void(int)>& showMap,
                    const std::function<void(const std::string&)>& changed,
                    int hotfixes, const std::function<void()>& usedHotfix, int modules) {
        using namespace cocos2d;
        if (!Node::init()) return false;
        setContentSize(size);
        onFinished = finished;
        resultAvailable = static_cast<bool>(finished);
        onChanged = changed;
        hotfixCount = hotfixes;
        onHotfixUsed = usedHotfix;
        const float width = size.width, height = size.height;
        // 四张场景已按站位留出地面，保留插画本色。
        if (!TOOLKITS::addBackground(*this,backgroundFile)) return false;

        topBar = BattleTopBar::create(battle.getPlayer().getHealth(),credits);
        hand = BattleHand::create(size);
        roleSprite = AnimatedRoleSprite::create(battle.getPlayer().getSpritePath(),
                                                battle.getPlayer().getAnimationFile());
        playerHp = HpBar::create(battle.getPlayer().getMaxHealth(),battle.getPlayer().getHealth());
        if (!topBar || !hand || !roleSprite || !playerHp) return false;
        topBar->setPosition(0,height);
        topBar->setAnchorPoint({0,1});
        addChild(topBar,10);
        relicBar = Node::create();
        relicBar->setPosition(505, height - 36);
        addChild(relicBar, 35);
        // 不同图集有不同的透明留白，按可见脚底对齐到血条上方。
        alignActor(*roleSprite, width*.266f, 435, 480);
        groundShadow(width*.266f,310);
        addChild(roleSprite,2);
        playerHp->setPosition(width*.266f,388);
        playerHp->setScale(1.04f);
        addChild(playerHp,4);
        addChild(hand,20);

        playerStates=Node::create();
        playerStates->setPosition({width*.266f,336});
        addChild(playerStates,5);
        aim=DrawNode::create();
        addChild(aim,23);

        tooltipPanel=Node::create();
        tooltipPanel->setAnchorPoint(Vec2::ANCHOR_MIDDLE);
        tooltipPanel->setContentSize({530, 180});
        tooltipPaper=TOOLKITS::addFrame(*tooltipPanel,"ui/paper.png",{58,58,396,396},.56f);
        addChild(tooltipPanel,50);
        tooltipName=TOOLKITS::addLabel(*tooltipPanel,"",30,{},TOOLKITS::ACCENT,true);
        tooltip=TOOLKITS::addLabel(*tooltipPanel,"",25,{},TOOLKITS::TEXT_COLOR,true);
        tooltip->setOverflow(Label::Overflow::SHRINK);
        tooltip->setAlignment(TextHAlignment::CENTER,TextVAlignment::CENTER);
        dismissHint();

        auto explainStat = [this](ui::Button* icon, const std::string& text, Vec2 center) {
            describe(icon, [text] { return text; }, center);
            icon->addClickEventListener([this, icon, text, center](Ref*) {
                if (!idle() || pendingCard >= 0) return;
                sound::play(sound::EffectEnum::TAP);
                hint(icon, text, center);
                hideTouchHint();
            });
        };
        auto orb=TOOLKITS::iconButton(*this,"hud/battle/energy.png",{174,281},176,{});
        energy=BATTLE_HUD::number(*orb,"",38,{88,89},{236,255,255,255});
        explainStat(orb, "算力\n用于打出指令，每回合重新补充。", {302,535});

        endTurnButton=EndTurnButton::create([this,&battle] {
            if (pendingCard >= 0) cancelSelection(battle);
            else finishTurn(battle);
        });
        endTurnButton->setPosition({width-154,291});
        addChild(endTurnButton,25);
        actionHint = label("", 24, {width - 170, 205}, 326, TOOLKITS::TEXT_COLOR);
        actionHint->setDimensions(326, 76);
        actionHint->setVerticalAlignment(TextVAlignment::CENTER);
        actionHint->setOverflow(Label::Overflow::SHRINK);
        actionHint->enableShadow(Color4B(6, 20, 35, 230), {1, -2});
        actionHint->setLocalZOrder(25);
        describe(endTurnButton,[&battle]{
            return battle.isOver() ? "继续旅程  [E]" : "结束回合  [E]\n弃置剩余手牌，敌人按意图行动。";
        }, {width-302,536});
        drawButton=TOOLKITS::iconButton(*this,"hud/battle/draw.png",{93,99},150,
            [this,&battle]{showPile(battle,battle.getDrawPile(),"抽牌堆 · 无序查看",true);});
        discardButton=TOOLKITS::iconButton(*this,"hud/battle/discard.png",{width-99,96},144,
            [this,&battle]{showPile(battle,battle.getDiscardPile(),"弃牌堆",false);});
        exhaustButton=TOOLKITS::iconButton(*this,"hud/battle/exhaust.png",{width-251,93},100,
            [this,&battle]{showPile(battle,battle.getExhaustPile(),"消耗堆",false);});
        drawCount=BATTLE_HUD::number(*drawButton,"",36,{117,35});
        discardCount=BATTLE_HUD::number(*discardButton,"",36,{106,34});
        exhaustCount=BATTLE_HUD::number(*exhaustButton,"",31,{77,23});
        describe(drawButton,[]{return "抽牌堆  [A]\n查看剩余指令，不显示抽取顺序。";},{391,207});
        describe(discardButton,[]{return "弃牌堆  [D]\n抽牌堆耗尽时，弃牌会重新洗入。";},{width-407,180});
        describe(exhaustButton,[]{return "消耗堆  [X]\n这些指令本场战斗不会被再次抽到。";},{width-494,220});
        hotfixButton=TOOLKITS::iconButton(*this,"hud/hotfix.png",{418,height-36},66,
            [this,&battle]{
                if (!idle() || pendingCard>=0 || battle.isOver() || hotfixCount<=0) return;
                if (!battle.useHotfix()) return;
                sound::play(sound::EffectEnum::HEAL);
                --hotfixCount;
                if (onHotfixUsed) onHotfixUsed();
                persist(battle);
                showEffect("cache-shield",roleSprite->getPosition());
                refresh(battle);
            });
        hotfixLabel=BATTLE_HUD::number(*hotfixButton,"",22,{53,13});
        describe(hotfixButton,[]{return "热修复\n点击消耗一瓶，恢复 12 额度。";}, {445,height-187});
        if (modules>0) {
            auto module=TOOLKITS::iconButton(*this,"hud/module.png",{60,height-127},86,{});
            BATTLE_HUD::number(*module,std::to_string(modules),21,{70,16});
            explainStat(module, "缓存模块\n每场战斗开始时获得 " +
                        std::to_string(3 * modules) + " 缓存。", {340,height-190});
        }
        auto deck=TOOLKITS::iconButton(*this,"hud/battle/draw.png",{width-163,height-36},62,
            [this,&battle]{showPile(battle,battle.getRunDeck(),"旅程牌组",false);});
        BATTLE_HUD::number(*deck,std::to_string(battle.getRunDeck().size()),21,{54,10});
        describe(deck,[]{return "旅程牌组 [C]\n不包括战斗中临时生成的指令。";},{width-298,height-186});
        auto settings=TOOLKITS::iconButton(*this,"hud/battle/menu.png",{width-60,height-36},60,
            [this,&battle]{ openMenu(battle); });
        describe(settings,[]{return "暂停  [Esc]\n继续、查看记录或返回标题。";},{width-298,height-186});
        if (showMap) {
            auto openMap = [this,&battle,showMap]{
                if (!idle() || pendingCard >= 0) return;
                persist(battle);
                showMap(battle.getPlayer().getHealth());
            };
            auto mapButton=TOOLKITS::iconButton(*this,"hud/battle/map.png",{width-267,height-36},65,openMap);
            describe(mapButton,[]{return "路线图  [M]\n查看已走过的路线和前方节点。";},{width-298,height-186});
            auto keys = EventListenerKeyboard::create();
            keys->onKeyPressed = [openMap](EventKeyboard::KeyCode key,Event*){
                if (key == EventKeyboard::KeyCode::KEY_M) openMap();
            };
            getEventDispatcher()->addEventListenerWithSceneGraphPriority(keys,this);
        }
        auto keyboard = EventListenerKeyboard::create();
        keyboard->onKeyPressed = [this,&battle](EventKeyboard::KeyCode key,Event*){
            using Key=EventKeyboard::KeyCode;
            if (key==Key::KEY_ESCAPE) {
                if (overlay) closeOverlay(battle);
                else if (pendingCard>=0) cancelSelection(battle);
                else openMenu(battle);
                return;
            }
            if (!idle() || pendingCard>=0) return;
            switch(key) {
                case Key::KEY_E: finishTurn(battle); break;
                case Key::KEY_L: showLog(battle); break;
                case Key::KEY_A: showPile(battle,battle.getDrawPile(),"抽牌堆 · 无序查看",true); break;
                case Key::KEY_D: showPile(battle,battle.getDiscardPile(),"弃牌堆",false); break;
                case Key::KEY_X: showPile(battle,battle.getExhaustPile(),"消耗堆",false); break;
                case Key::KEY_C: showPile(battle,battle.getRunDeck(),"旅程牌组",false); break;
                default: break;
            }
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard,this);
#if COCOS2D_DEBUG > 0
        auto debugKeys = EventListenerKeyboard::create();
        debugKeys->onKeyPressed = [this,&battle](EventKeyboard::KeyCode key,Event*){
            if (key!=EventKeyboard::KeyCode::KEY_K || !idle() || !resultAvailable || battle.isOver()) return;
            resultAvailable=false;
            endTurnButton->setEnabled(false);
            onFinished(true,battle.getPlayer().getHealth());
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(debugKeys,this);
#endif
        auto mouse = EventListenerMouse::create();
        mouse->onMouseDown = [this,&battle](EventMouse* event){
            if (event->getMouseButton() == EventMouse::MouseButton::BUTTON_RIGHT)
                cancelSelection(battle);
        };
        mouse->onMouseMove=[this,&battle](EventMouse* event){
            if (idle() && pendingCard>=0) drawAim({event->getCursorX(),event->getCursorY()});
        };
        auto playerHit=ui::Layout::create();
        playerHit->setContentSize({470,580});
        playerHit->setPosition({width*.266f-235,312});
        addChild(playerHit,5);
        auto inspectPlayer = [this,&battle,playerHit]{
            if (!idle() || pendingCard>=0) return;
            const auto& hero=battle.getPlayer();
            std::string text=hero.getName()+" · "+battle.getResourceName()+" "+
                std::to_string(battle.getResource())+"\n";
            switch(hero.getId()) {
                case RoleIdEnum::DEEP_SEEK: text+="每回合首张技能获得 1 推演，上限 9。"; break;
                case RoleIdEnum::GPT: text+="每回合首次使用每种牌型获得 1 工具调用。集齐 3 层抽 1 张，获得 4 缓存。"; break;
                default: text+="每回合首次施加负面状态获得 1 誓约。Clawd 钳击进度 "+
                    std::to_string(battle.getClawdProgress())+"/3。"; break;
            }
            if (!battle.getSealedPile().empty()) text+="\n封存 "+std::to_string(battle.getSealedPile().size())+" 张";
            for (auto id:battle.getPowers()) text+="\n"+std::string(getCard(id).name)+" · "+describeCard(getCard(id));
            hint(playerHit,text+statuses(hero),{903,716});
        };
        TOOLKITS::hover(*playerHit,inspectPlayer,[this,playerHit]{dismissHint(playerHit);});
        playerHit->setTouchEnabled(true);
        playerHit->addClickEventListener([this, inspectPlayer](Ref*) {
            inspectPlayer();
            hideTouchHint();
        });
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse,this);
        auto impact = EventListenerCustom::create(AnimationFrameDisplayedNotification,
            [this,&battle](EventCustom* event){
                const auto* frame=static_cast<AnimationFrame::DisplayedEventInfo*>(event->getUserData());
                if (frame && frame->userInfo && !animations.empty() &&
                    frame->target==animations.front().actor && frame->userInfo->count("impact"))
                    playImpact(battle);
            });
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(impact,this);
        refresh(battle);
        persist(battle);
        return true;
    }

    static void alignActor(AnimatedRoleSprite& sprite, float x, float height, float width) {
        const auto rect = sprite.getTextureRect().size;
        const float scale = std::min(height / rect.height, width / rect.width);
        sprite.setScale(scale);
        const float bottom = sprite.getAnchorPointInPoints().y - sprite.getOffsetPosition().y;
        sprite.setPosition(x, 430 + bottom * scale);
    }

    void rebuildEnemies(Battle& battle) {
        using namespace cocos2d;
        for (const auto& enemy: enemies) {
            for (auto* node: {static_cast<Node*>(enemy.sprite),enemy.intent,enemy.state,
                              static_cast<Node*>(enemy.shadow),static_cast<Node*>(enemy.hp),
                              static_cast<Node*>(enemy.marker),static_cast<Node*>(enemy.hit)})
                if (node) node->removeFromParent();
        }
        enemies.clear();
        const auto size=getContentSize();
        const int count=battle.getEnemyCount();
        const float spacing=std::min(count==1 ? 530.f:387.f, 896.f/std::max(1,count));
        for (int i=0;i<count;++i) {
            const auto& foe=battle.getEnemyAt(i);
            const float x=size.width*(count==1?.714f:count==2?.717f:.733f)+(i-(count-1)*.5f)*spacing;
            EnemyWidget widget;
            widget.sprite=AnimatedRoleSprite::create(foe.getSpritePath(),foe.getAnimationFile());
            if (!widget.sprite)
                widget.sprite=AnimatedRoleSprite::create("characters/enemies/prompt_gateway/BitNibbler/portrait.png","");
            if (!widget.sprite) continue;
            const auto tier=getTierOfCode(static_cast<int>(foe.getId()));
            const bool boss=tier==MonsterTierEnum::BOSS;
            const bool elite=tier==MonsterTierEnum::ELITE;
            const bool drone=foe.getId()==RoleIdEnum::MINI_AGENT;
            const float height=drone ? 158.f : boss ? 468.f : elite ? 414.f :
                foe.isMinion() ? 218.f : count==1 ? 334.f : 303.f;
            const float limit=drone ? 181.f : boss ? 496.f : elite ? 434.f : 368.f;
            alignActor(*widget.sprite,x,height,std::min(limit,spacing-24));
            const float footprint=widget.sprite->getTextureRect().size.width * widget.sprite->getScale();
            widget.shadow=groundShadow(x,footprint*.86f);
            addChild(widget.sprite,2);
            // 图集按脚底定位。悬空动作只作用于存活的飞行单位。
            widget.groundY=widget.sprite->getPositionY();
            float lift=0;
            switch(foe.getId()) {
                case RoleIdEnum::MINI_AGENT: lift=68; break;
                case RoleIdEnum::OVERLOAD_CORE:
                case RoleIdEnum::ISOLATED_AGENT:
                case RoleIdEnum::HALLUCINATION_ECHO:
                case RoleIdEnum::SAFETY_REVIEWER:
                case RoleIdEnum::CURATOR:
                case RoleIdEnum::THE_LIMIT: lift=20; break;
                default: break;
            }
            if (lift>0 && foe.isAlive()) {
                const float bob=drone?14.f:9.f;
                widget.sprite->setPositionY(widget.groundY+lift);
                widget.sprite->runAction(RepeatForever::create(Sequence::create(
                    EaseSineInOut::create(MoveBy::create(1.1f,{0,bob})),
                    EaseSineInOut::create(MoveBy::create(1.1f,{0,-bob})),nullptr)));
            }
            const float head=430+lift+widget.sprite->getTextureRect().size.height*widget.sprite->getScale();
            widget.intent=Node::create();
            widget.intent->setPosition({x,std::min(939.f,head+70)});
            widget.intent->runAction(RepeatForever::create(Sequence::create(
                EaseSineInOut::create(MoveBy::create(.82f,{0,8})),
                EaseSineInOut::create(MoveBy::create(.82f,{0,-8})),nullptr)));
            addChild(widget.intent,6);
            widget.hp=HpBar::create(foe.getMaxHealth(),foe.getHealth());
            widget.hp->setPosition(x,388);
            widget.hp->setScale(std::min(drone?.77f:boss?1.21f:elite?1.07f:.94f,(spacing-57)/widget.hp->getContentSize().width));
            addChild(widget.hp,4);
            widget.state=Node::create();
            widget.state->setPosition({x,336});
            addChild(widget.state,5);
            widget.marker=DrawNode::create();
            widget.marker->drawCircle({0,0},65,0,48,false,1.8f,.55f,Color4F(.96f,.78f,.30f,.9f));
            const Vec2 triangle[]={{-12,0},{12,0},{0,-18}};
            widget.marker->drawSolidPoly(triangle,3,Color4F(.96f,.78f,.30f,1));
            widget.marker->setPosition(x,442);
            addChild(widget.marker,1);
            widget.hit=ui::Layout::create();
            widget.hit->setContentSize({spacing-10,std::min(688.f,head+130-312)});
            widget.hit->setAnchorPoint({.5f,.5f});
            widget.hit->setPosition({x,312+widget.hit->getContentSize().height*.5f});
            widget.hit->setTouchEnabled(true);
            addChild(widget.hit,5);
            auto inspectEnemy = [this,&battle,i,hit=widget.hit] {
                if (!idle() || i>=battle.getEnemyCount()) return;
                const auto& target=battle.getEnemyAt(i);
                if (!target.isAlive()) return;
                if (pendingCard>=0) {
                    if (selectedTarget!=i) { selectedTarget=i; refresh(battle); }
                }
                auto text=target.getName();
                if (target.isMinion()) text+=" · 召唤物";
                if (wiki::showIntent() && !battle.isOver())
                    text+="  ·  本回合意图\n"+battle.intentHint(static_cast<int>(i));
                const auto rule=target.describeMechanic();
                if (!rule.empty()) text+="\n"+rule;
                const auto current=statuses(target);
                if (!current.empty()) text+="\n\n当前状态"+current;
                hint(hit,text,{hit->getPositionX()-455,735},656);
            };
            TOOLKITS::hover(*widget.hit,inspectEnemy,[this,hit=widget.hit]{dismissHint(hit);});
            widget.hit->addClickEventListener([this,&battle,i,inspectEnemy](Ref*){
                if (!idle() || !battle.getEnemyAt(i).isAlive()) return;
                selectedTarget=i;
                if (pendingCard>=0) chooseOrPlay(battle);
                else {
                    refresh(battle);
                    inspectEnemy();
                    hideTouchHint();
                }
            });
            enemies.push_back(widget);
        }
        enemyGeneration=battle.getEnemyGeneration();
    }

    void showPlayerHealth(const Battle& battle, int health, int block) {
        topBar->setHealth(health,battle.getPlayer().getMaxHealth());
        playerHp->updateHealth(health,block);
    }

    void refresh(Battle& battle) {
        if (!animations.empty()) return;
        const auto& player=battle.getPlayer();
        if (enemyGeneration!=battle.getEnemyGeneration() || enemies.size()!=static_cast<std::size_t>(battle.getEnemyCount()))
            rebuildEnemies(battle);
        if (relicTurn != battle.getTurn()) {
            relicTurn = battle.getTurn();
            wiki::fillRelicBar(*relicBar, battle.getRelics(), relicTurn);
        }
        showPlayerHealth(battle,player.getHealth(),player.getBlock());
        energy->setString(std::to_string(player.getEnergy())+"/"+std::to_string(player.getMaxEnergy()));
        BATTLE_HUD::setStates(*playerStates,player,384,&battle);
        const bool over=battle.isOver();
        if (!player.isAlive() && !playerDied) {
            playerDied=true;
            fallen(roleSprite);
        }
        if (selectedTarget<0 || selectedTarget>=battle.getEnemyCount() || !battle.getEnemyAt(selectedTarget).isAlive()) {
            selectedTarget=0;
            for (int i=0;i<battle.getEnemyCount();++i)
                if (battle.getEnemyAt(i).isAlive()) {selectedTarget=i;break;}
        }
        for (std::size_t i=0;i<enemies.size();++i) {
            const auto& foe=battle.getEnemyAt(static_cast<int>(i));
            auto& widget=enemies[i];
            widget.hp->updateHealth(foe.getHealth(),foe.getBlock());
            widget.hp->setVisible(foe.isAlive());
            widget.intent->setVisible(foe.isAlive() && !over && wiki::showIntent());
            widget.state->setVisible(foe.isAlive());
            if (widget.intent->isVisible()) BATTLE_HUD::setIntent(*widget.intent,battle.previewIntent(static_cast<int>(i)));
            BATTLE_HUD::setStates(*widget.state,foe,widget.hp->getContentSize().width*widget.hp->getScale());
            if (foe.isAlive() && widget.died) {
                widget.died=false;
                widget.sprite->setRotation(0);
                widget.sprite->setOpacity(255);
                widget.sprite->playAnimation("idle");
            }
            if (!foe.isAlive() && !widget.died) {
                landEnemy(widget);
                fallen(widget.sprite);
            }
            widget.marker->setVisible(foe.isAlive() && !over && pendingCard>=0 && static_cast<int>(i)==selectedTarget);
            widget.hit->setTouchEnabled(!over && !overlay && foe.isAlive());
        }
        actionHint->setVisible(!overlay);
        actionHint->setTextColor(pendingCard >= 0 ? Color4B(255, 224, 138, 255) : Color4B::WHITE);
        actionHint->setString(over ? "点击查看战斗结果" : pendingCard >= 0 ?
            "点选敌人出牌" : player.getEnergy() == 0 ?
            "算力已用完" : "轻触出牌 · 长按看牌\n点选角色查看状态");
        const bool ready=!overlay && pendingCard<0;
        endTurnButton->setEnabled(!overlay && (!over || resultAvailable));
        endTurnButton->setOpacity(endTurnButton->isEnabled()?255:150);
        if (over) endTurnButton->showBattleResult(player.isAlive());
        else endTurnButton->setTitleText(pendingCard >= 0 ? "取消选择" : "结束回合");
        hotfixButton->setVisible(hotfixCount>0);
        hotfixLabel->setString(std::to_string(hotfixCount));
        hotfixButton->setEnabled(ready && !over && hotfixCount>0 && player.getHealth()<player.getMaxHealth());
        hotfixButton->setOpacity(hotfixButton->isEnabled()?255:155);
        drawCount->setString(std::to_string(battle.getDrawPileCount()));
        discardCount->setString(std::to_string(battle.getDiscardPileCount()));
        exhaustCount->setString(std::to_string(battle.getExhaustCount()));
        exhaustButton->setVisible(battle.getExhaustCount()>0);
        if (pendingCard<0) aim->clear();
        hand->refresh(battle,[this,&battle](std::size_t index,CardTypeEnum){
            if (!idle() || battle.isOver()) return;
            dismissHint();
            pendingCard=static_cast<int>(index);
            if (battle.cardNeedsTarget(index)) {
                refresh(battle);
                if (selectedTarget>=0 && selectedTarget<static_cast<int>(enemies.size()))
                    drawAim(enemies[selectedTarget].sprite->getPosition());
            } else chooseOrPlay(battle);
        },!overlay && pendingCard<0,pendingCard,selectedTarget);
    }

    void cancelSelection(Battle& battle) {
        if (!animations.empty() || overlay) return;
        sound::play(sound::EffectEnum::BACK);
        pendingCard=-1;
        dismissHint();
        refresh(battle);
    }

    void chooseOrPlay(Battle& battle) {
        if (pendingCard<0) return;
        const auto index=static_cast<std::size_t>(pendingCard);
        const auto options=battle.getChoiceCards(index);
        const auto id=battle.getHand()[index];
        auto choose=[this,&battle](std::size_t i) {
            const auto index=static_cast<int>(i);
            overlay->removeFromParent();
            overlay=nullptr;
            playCard(battle,index);
        };
        if (!options.empty()) {
            const auto base=baseCard(id);
            const auto title=base==CardIdEnum::GPT_WISH ? "许愿机  ·  选择一张牌立即免费打出" :
                base==CardIdEnum::GPT_IMAGE_COPY ? "GPT Image  ·  选择一张技能复制" :
                "Let Me Go  ·  选择一张牌弃置";
            openOverlay(title,true);
            showCards(options,choose,base!=CardIdEnum::LET_ME_GO);
        } else {
            const auto choices=battle.getCardChoices(index,selectedTarget);
            if (choices.empty()) {playCard(battle,-1);return;}
            openOverlay("选择指令分支");
            auto card=CardButton::create(getCard(id),true,index,{},
                                         battle.getCardCost(index),battle.describeHandCard(index,selectedTarget));
            card->setTouchEnabled(false);
            card->setPosition({584,550});
            card->setScale(1.88f);
            overlay->addChild(card,2);
            auto scroll=ui::ScrollView::create();
            scroll->setContentSize({800,620});
            scroll->setPosition({872,240});
            scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
            const float height=std::max(620.f,choices.size()*92.f+30);
            scroll->setInnerContainerSize({800,height});
            overlay->addChild(scroll,2);
            enableWheel(*scroll);
            const float top=height*.5f+(choices.size()-1)*46.f;
            for (std::size_t i=0;i<choices.size();++i) {
                auto button = TOOLKITS::addButton(*scroll,choices[i],{400,top-i*92.f},{596,78},
                    [choose,i]{choose(i);},29);
                if (baseCard(id) == CardIdEnum::AGENT_EXECUTE)
                    TOOLKITS::addArt(*button,i == 0 ? "hud/battle/attack.png" : "hud/battle/defend.png",
                                     {56,39},{57,57});
            }
        }
        TOOLKITS::addButton(*overlay,"取消",{960,145},{310,66},
            [this,&battle]{closeOverlay(battle);},26,TOOLKITS::ButtonStyleEnum::BACK);
        hand->setInputEnabled(false);
        endTurnButton->setEnabled(false);
    }

    void playCard(Battle& battle,int choice) {
        if (!idle() || pendingCard<0 || static_cast<std::size_t>(pendingCard)>=battle.getHand().size()) return;
        const auto index=static_cast<std::size_t>(pendingCard);
        const auto id = battle.getHand()[index];
        const auto& card=getCard(id);
        const bool attack=card.type==CardTypeEnum::ATTACK ||
            (baseCard(id)==CardIdEnum::AGENT_EXECUTE && choice==0);
        // const Enemy* 只用于辨认和读取同一个敌人，无法保留过去的生命值。把 health 与 block 单独复制，结算后才能计算差值。
        class BeforeHit {
           public:
            const Enemy* enemy;
            int health;
            int block;
        };
        std::vector<BeforeHit> previous;
        for (int i=0;i<battle.getEnemyCount();++i) {
            const auto& foe=battle.getEnemyAt(i);
            previous.push_back({&foe,foe.getHealth(),foe.getBlock()});
        }
        if (!battle.tryPlayCard(index,selectedTarget,choice)) {
            sound::play(sound::EffectEnum::DENY);
            pendingCard=-1;refresh(battle);return;
        }
        pendingCard=-1;
        persist(battle);
        const auto destination=card.type==CardTypeEnum::POWER ? playerStates->getPosition() :
            card.keywords.contains(CardKeywordEnum::EXHAUST) ? exhaustButton->getPosition() : discardButton->getPosition();
        lockInput();
        hand->playTo(index,destination);
        BattleAnimation animation;
        animation.actor=roleSprite;
        animation.action=attack?"attack":"skill";
        animation.projectile=attack;
        for (std::size_t i=0;i<previous.size() && i<enemies.size();++i) {
            // 亡语可能已替换站位。BattleField 保留旧对象，先播完原目标的受击。
            const auto& foe=*previous[i].enemy;
            const int hp=previous[i].health-foe.getHealth();
            const int block=std::max(0,previous[i].block-foe.getBlock());
            if (hp>0 || block>0)
                animation.reactions.push_back({enemies[i].sprite,foe.getHealth(),foe.getBlock(),hp,block});
        }
        if (!attack) {
            const bool oath = battle.getPlayer().getId() == RoleIdEnum::CLAUDE;
            showEffect(oath ? "oath-sigil" : "cache-shield", roleSprite->getPosition());
        }
        animations.push_back(std::move(animation));
        playNext(battle);
    }

    void finishTurn(Battle& battle) {
        if (!idle() || pendingCard>=0) return;
        if (battle.isOver()) {
            if (resultAvailable) {
                resultAvailable=false;endTurnButton->setEnabled(false);
                onFinished(battle.getPlayer().isAlive(),battle.getPlayer().getHealth());
            }
            return;
        }
        endTurnButton->setTitleText("敌方回合");
        endingTurn = true;
        sound::play(sound::EffectEnum::TURN);
        battle.endTurn();
        persist(battle);
        for (const auto& receipt: battle.getLastEnemyActions()) {
            BattleAnimation animation;
            if (receipt.index<0) {
                if (receipt.healthLost<=0 && receipt.blockLost<=0) continue;
                animation.actor=roleSprite;
                animation.action=receipt.healthAfter>0?"hurt":"die";
                animation.selfLoss=receipt;
                if (receipt.healthAfter<=0) playerDied=true;
            } else {
                if (receipt.index>=static_cast<int>(enemies.size())) continue;
                const bool attack=receipt.attack;
                animation.actor=enemies[receipt.index].sprite;
                animation.action=attack?"attack":"skill";
                if (attack || receipt.healthLost>0 || receipt.blockLost>0)
                    animation.reactions.push_back({roleSprite,receipt.healthAfter,receipt.blockAfter,
                                                   receipt.healthLost,receipt.blockLost});
            }
            animations.push_back(std::move(animation));
        }
        if (animations.empty()) {
            BattleAnimation pause;
            pause.actor=roleSprite;
            pause.action="skill";
            animations.push_back(std::move(pause));
        }
        lockInput();
        playNext(battle);
    }

    void lockInput() {
        actionHint->setString("指令执行中…");
        actionHint->setTextColor(Color4B::WHITE);
        hand->setInputEnabled(false);
        endTurnButton->setEnabled(false);
        hotfixButton->setEnabled(false);
        endTurnButton->setOpacity(145);
        dismissHint();
        aim->clear();
        for (auto& enemy:enemies) enemy.marker->setVisible(false);
        for (auto& enemy:enemies) enemy.hit->setTouchEnabled(false);
    }

    void playNext(Battle& battle) {
        auto& current=animations.front();
        unfinishedActions=1+static_cast<int>(current.reactions.size());
        auto actor=current.actor;
        const auto action=current.action;
        if (action=="attack") sound::play(sound::EffectEnum::CAST);
        if (action=="skill") sound::play(sound::EffectEnum::SPELL);
        if (actor!=roleSprite && action=="skill") showEffect("noise-burst",actor->getPosition());
        const auto& loss=current.selfLoss;
        if (loss.healthLost>0 || loss.blockLost>0) {
            sound::play(loss.healthLost>0 ? sound::EffectEnum::HIT : sound::EffectEnum::SHIELD);
            showPlayerHealth(battle,loss.healthAfter,loss.blockAfter);
            if (loss.healthLost>0)
                floatingText(actor->getPosition()+cocos2d::Vec2(0,125),
                             "额度流失 −"+std::to_string(loss.healthLost),
                             cocos2d::Color4B(213,155,255,255));
            if (loss.blockLost>0) {
                showEffect("cache-shield",actor->getPosition());
                floatingText(actor->getPosition()+cocos2d::Vec2(0,75),
                             "缓存 −"+std::to_string(loss.blockLost),cocos2d::Color4B(125,239,247,255),26);
            }
        }
        const auto playback=action=="die"?Playback::ONCE:Playback::ONCE_THEN_IDLE;
        const auto finished=[this,&battle]{playImpact(battle);finishAction(battle);};
        if (!actor->playAnimation(action,playback,1.25f,finished)) {
            // 未配图集的敌人按攻击方向前冲，受击和倒下也要等动作结束再开放输入。
            if (action=="die") {
                actor->stopAllActions();
                actor->runAction(cocos2d::Sequence::create(
                    cocos2d::Spawn::create(cocos2d::RotateTo::create(.3f,-78),
                                           cocos2d::FadeTo::create(.3f,100),nullptr),
                    cocos2d::CallFunc::create(finished),nullptr));
            } else {
                actor->runAction(cocos2d::Sequence::create(
                    cocos2d::EaseSineOut::create(cocos2d::MoveBy::create(.16f,{-54,16})),
                    cocos2d::CallFunc::create([this,&battle]{playImpact(battle);}),
                    cocos2d::EaseSineInOut::create(cocos2d::MoveBy::create(.22f,{54,-16})),
                    cocos2d::CallFunc::create(finished),nullptr));
            }
        }
    }

    void playImpact(Battle& battle) {
        if (animations.empty() || animations.front().impactStarted) return;
        auto& current=animations.front();
        current.impactStarted=true;
        // 一次群攻只在首个投射物抵达时发声。任一目标扣血便用命中声。
        const bool damaged = std::any_of(current.reactions.begin(), current.reactions.end(),
                                         [](const Reaction& reaction) { return reaction.healthLost > 0; });
        for (const auto& reaction:current.reactions) {
            const bool first = &reaction == &current.reactions.front();
            auto hit=[this,&battle,reaction,damaged,first]{
                if (first) sound::play(damaged ? sound::EffectEnum::HIT : sound::EffectEnum::SHIELD);
                showEffect(reaction.blockLost>0 && reaction.healthLost==0?"cache-shield":"token-hit",
                           reaction.target->getPosition());
                if (reaction.healthLost>0)
                    floatingText(reaction.target->getPosition()+cocos2d::Vec2(0,125),
                        "−"+std::to_string(reaction.healthLost),cocos2d::Color4B(255,145,122,255));
                if (reaction.blockLost>0 || reaction.healthLost==0)
                    floatingText(reaction.target->getPosition()+cocos2d::Vec2(0,75),
                        reaction.blockLost>0?"缓存 −"+std::to_string(reaction.blockLost):"伤害抵消",
                        cocos2d::Color4B(125,239,247,255),26);
                const bool alive=reaction.healthAfter>0;
                if (reaction.target==roleSprite) {
                    showPlayerHealth(battle,reaction.healthAfter,reaction.blockAfter);
                    if (!alive) playerDied=true;
                } else {
                    for (auto& enemy:enemies) {
                        if (enemy.sprite!=reaction.target) continue;
                        enemy.hp->updateHealth(reaction.healthAfter,reaction.blockAfter);
                        if (!alive) landEnemy(enemy);
                        break;
                    }
                }
                const auto done=[this,&battle]{finishAction(battle);};
                if (!reaction.target->playAnimation(alive?"hurt":"die",
                    alive?Playback::ONCE_THEN_IDLE:Playback::ONCE,1.25f,done)) {
                    if (alive) {
                        reaction.target->runAction(cocos2d::Sequence::create(
                            cocos2d::TintTo::create(.10f,255,100,100),
                            cocos2d::TintTo::create(.14f,255,255,255),
                            cocos2d::CallFunc::create(done),nullptr));
                    } else {
                        reaction.target->stopAllActions();
                        reaction.target->runAction(cocos2d::Sequence::create(
                            cocos2d::Spawn::create(cocos2d::RotateTo::create(.3f,-78),
                                                   cocos2d::FadeTo::create(.3f,100),nullptr),
                            cocos2d::CallFunc::create(done),nullptr));
                    }
                }
            };
            auto projectile=current.projectile? cocos2d::Sprite::create("effects/token-fragment.png"):nullptr;
            if (!projectile) {
                hit();
                continue;
            }
            projectile->setPosition(current.actor->getPosition()+cocos2d::Vec2(50,65));
            projectile->setScale(.26f);
            addChild(projectile,15);
            const auto end=reaction.target->getPosition()+cocos2d::Vec2(0,40);
            projectile->runAction(cocos2d::Sequence::create(
                cocos2d::Spawn::create(cocos2d::MoveTo::create(.24f,end),
                                      cocos2d::RotateBy::create(.24f,160),nullptr),
                cocos2d::CallFunc::create(hit),cocos2d::RemoveSelf::create(),nullptr));
        }
    }

    void finishAction(Battle& battle) {
        CCASSERT(unfinishedActions>0,"Battle action must complete exactly once");
        if (--unfinishedActions>0) return;
        animations.pop_front();
        // 中毒、反伤和主动消耗额度也可能致死。等倒地结束再交还操作。
        if (animations.empty()) {
            for (std::size_t i=0; i<enemies.size(); ++i) {
                auto& widget=enemies[i];
                if (widget.died || battle.getEnemyAt(static_cast<int>(i)).isAlive()) continue;
                landEnemy(widget);
                widget.hp->updateHealth(0);
                animations.push_back({widget.sprite,"die"});
            }
            if (!playerDied && !battle.getPlayer().isAlive()) {
                playerDied=true;
                showPlayerHealth(battle,0,0);
                animations.push_back({roleSprite,"die"});
            }
        }
        if (!animations.empty()) {playNext(battle);return;}
        if (battle.isOver())
            sound::play(battle.getPlayer().isAlive() ? sound::EffectEnum::WIN : sound::EffectEnum::LOSS);
        else if (endingTurn) sound::play(sound::EffectEnum::PAPER);
        endingTurn = false;
        refresh(battle);
        if (!battle.isOver() && battle.getPlayer().hasBuff(BuffTypeEnum::DAZE) &&
            battle.getCardsPlayedThisTurn()>=Battle::DAZE_CARD_LIMIT) finishTurn(battle);
    }

    void landEnemy(EnemyWidget& enemy) {
        enemy.died=true;
        enemy.intent->setVisible(false);
        enemy.state->setVisible(false);
        auto sprite=enemy.sprite;
        sprite->stopAllActions();
        if (sprite->getPositionY()>enemy.groundY)
            sprite->runAction(cocos2d::EaseSineIn::create(cocos2d::MoveTo::create(
                .32f,{sprite->getPositionX(),enemy.groundY})));
    }

    void fallen(AnimatedRoleSprite* sprite) {
        if (sprite->playAnimation("die",Playback::ONCE)) return;
        sprite->stopAllActions();
        sprite->runAction(cocos2d::Spawn::create(
            cocos2d::RotateTo::create(.3f,-78),cocos2d::FadeTo::create(.3f,100),nullptr));
    }

    void floatingText(cocos2d::Vec2 position,const std::string& value,cocos2d::Color4B color,
                      float fontSize=37) {
        auto text=label(value,fontSize,position,330,color);
        text->setLocalZOrder(40);
        text->enableShadow(cocos2d::Color4B(4,10,19,220),{2,-2});
        text->runAction(cocos2d::Sequence::create(
            cocos2d::Spawn::create(cocos2d::MoveBy::create(.8f,{0,75}),
                                  cocos2d::FadeOut::create(.8f),nullptr),
            cocos2d::RemoveSelf::create(),nullptr));
    }

    void showEffect(const std::string& name,cocos2d::Vec2 position) {
        using namespace cocos2d;
        // 整份加载以保留 format=2 和图集相对路径。只复制 frames 会被按 v1 解析。
        auto cache = AnimationCache::getInstance();
        auto animation = cache->getAnimation(name);
        if (!animation) {
            cache->addAnimationsWithFile("effects/sheets/animations.plist");
            animation = cache->getAnimation(name);
        }
        if (!animation || animation->getFrames().empty()) return;
        auto effect=Sprite::createWithSpriteFrame(animation->getFrames().front()->getSpriteFrame());
        effect->setPosition(position);
        effect->setScale(.55f);
        addChild(effect,14);
        effect->runAction(Sequence::create(Animate::create(animation),RemoveSelf::create(),nullptr));
    }

    void openOverlay(const std::string& title,bool gallery=false) {
        using namespace cocos2d;
        const auto size=getContentSize();
        dismissHint();
        aim->clear();
        overlay=TOOLKITS::addOverlay(*this, gallery ? 200 : 141);
        if (!gallery) TOOLKITS::addPanel(*overlay,{size.width*.5f,526},{1390,910});
        auto banner = TOOLKITS::addHeading(*overlay, title, {size.width*.5f,967}, gallery ? 1000 : 682);
        TOOLKITS::animatePanel(*banner);
    }

    void closeOverlay(Battle& battle) {
        if (!overlay) return;
        overlay->removeFromParent();overlay=nullptr;
        pendingCard=-1;
        dismissHint();
        refresh(battle);
    }

    void openMenu(Battle& battle) {
        using namespace cocos2d;
        if (!idle() || pendingCard>=0) return;
        dismissHint();
        overlay = TOOLKITS::addOverlay(*this);
        TOOLKITS::addPanel(*overlay,{960,538},{1140,694});
        TOOLKITS::addHeading(*overlay,"暂停",{960,874},490,90);
        sound::addControls(*overlay, 683);
        TOOLKITS::divider(*overlay, {960, 565}, 944);
        wiki::addIntentToggle(*overlay,{1210,498});
        TOOLKITS::addButton(*overlay,"限界百科",{1210,396},{452,82},[this,&battle]{
            wiki::open(*overlay,battle.getRelics());
        });
        TOOLKITS::addButton(*overlay,"遗物  ·  "+std::to_string(battle.getRelics().owned.count()),
            {1210,294},{452,82},[this,&battle]{wiki::open(*overlay,battle.getRelics(),true);});
        TOOLKITS::addButton(*overlay,"继续战斗",{710,498},{452,82},[this,&battle]{closeOverlay(battle);},
                             32,TOOLKITS::ButtonStyleEnum::PRIMARY);
        TOOLKITS::addButton(*overlay,"战斗记录",{710,396},{452,82},[this,&battle]{
            closeOverlay(battle);
            showLog(battle);
        });
        TOOLKITS::addButton(*overlay,training ? "退出训练（不保存）" : "保存并返回标题",{710,294},{452,82},[this,&battle]{
            if (!returnToTitle) return;
            persist(battle);
            returnToTitle();
        },32,TOOLKITS::ButtonStyleEnum::BACK);
        hand->setInputEnabled(false);
        endTurnButton->setEnabled(false);
    }

    void showLog(Battle& battle) {
        using namespace cocos2d;
        if (!idle() || pendingCard>=0) return;
        openOverlay("战斗记录  ·  第 "+std::to_string(battle.getTurn())+" 回合");
        const auto size=getContentSize();
        auto scroll=ui::ScrollView::create();
        scroll->setContentSize({1180,686});
        scroll->setPosition({370,204});
        scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
        scroll->setBounceEnabled(true);
        const float innerHeight=std::max(686.f,battle.getLog().size()*54.0f+22);
        scroll->setInnerContainerSize({1180,innerHeight});
        overlay->addChild(scroll,2);
        int index=0;
        for (const auto& entry:battle.getLog()) {
            ++index;
            const float y = innerHeight + 14 - index * 54.f;
            const bool turn = entry.starts_with("第 ") || entry.starts_with("回合结束");
            const auto icon = turn ? "ui/book.png" : entry.starts_with("抽牌") ? "hud/battle/draw.png" :
                entry.starts_with("弃置") ? "hud/battle/discard.png" : "ui/scroll.png";
            TOOLKITS::addArt(*scroll,icon,{46,y},{42,42});
            auto line = TOOLKITS::addLabel(*scroll,entry,turn ? 31 : 27,{98,y},
                                          turn ? TOOLKITS::ACCENT : TOOLKITS::TEXT_COLOR);
            line->setDimensions(1040,50);
            line->setVerticalAlignment(TextVAlignment::CENTER);
            line->setOverflow(Label::Overflow::SHRINK);
        }
        enableWheel(*scroll);
        scroll->jumpToBottom();
        TOOLKITS::addButton(*overlay,"返回战斗",{size.width*.5f,142},{340,70},
            [this,&battle]{closeOverlay(battle);},27,TOOLKITS::ButtonStyleEnum::BACK);
        hand->setInputEnabled(false);
        endTurnButton->setEnabled(false);
    }

    void showPile(Battle& battle,std::vector<CardIdEnum> cards,
                  const std::string& title,bool hideOrder) {
        using namespace cocos2d;
        if (!idle() || pendingCard>=0) return;
        if (hideOrder) std::sort(cards.begin(),cards.end(),[](auto left,auto right){
            return static_cast<int>(left)<static_cast<int>(right);
        });
        openOverlay(title+"  ·  "+std::to_string(cards.size())+" 张",true);
        showCards(cards);
        TOOLKITS::addButton(*overlay,"返回战斗",{getContentSize().width*.5f,122},{340,70},
            [this,&battle]{closeOverlay(battle);},27,TOOLKITS::ButtonStyleEnum::BACK);
        hand->setInputEnabled(false);
        endTurnButton->setEnabled(false);
    }

    static void enableWheel(cocos2d::ui::ScrollView& scroll) {
        using namespace cocos2d;
        if (scroll.getInnerContainerSize().height <= scroll.getContentSize().height) return;
        auto mouse=EventListenerMouse::create();
        mouse->onMouseScroll=[&scroll](EventMouse* event) {
            const float range=scroll.getInnerContainerSize().height-scroll.getContentSize().height;
            const float y=scroll.getInnerContainerPosition().y+event->getScrollY()*55.f;
            scroll.jumpToPercentVertical(std::clamp(100+100*y/range,0.f,100.f));
        };
        scroll.getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse,&scroll);
    }

    void showCards(const std::vector<CardIdEnum>& cards,
                   std::function<void(std::size_t)> choose={}, bool freeCopy=false) {
        using namespace cocos2d;
        const auto size=getContentSize();
        auto scroll=ui::ScrollView::create();
        scroll->setContentSize({size.width-280,size.height-330});
        scroll->setPosition({140,180});
        scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
        scroll->setBounceEnabled(true);
        const int total=static_cast<int>(cards.size());
        const int columns=total<=5 ? 5:6;
        const int rows=std::max(1,(total+columns-1)/columns);
        const float scale=rows==1 ? (total<=3 ? 1.70f:1.38f) : 1.03f;
        const float gap=rows==1 ? (total<=3 ? 400.f:300.f) : 248.f;
        const float step=rows==1?460.f:330.f;
        const float innerHeight=std::max(size.height-330,rows*step+74.f);
        const float top=(innerHeight+(rows-1)*step)*.5f;
        scroll->setInnerContainerSize({size.width-280,innerHeight});
        scroll->setScrollBarEnabled(innerHeight>size.height-330);
        overlay->addChild(scroll,2);
        for (std::size_t i=0;i<cards.size();++i) {
            const auto id=freeCopy ? copyCard(cards[i]) : cards[i];
            auto card=CardButton::create(getCard(id),true,i,
                [choose](std::size_t selected, CardTypeEnum){ if (choose) choose(selected); });
            card->setPropagateTouchEvents(true);
            card->setScale(scale);
            TOOLKITS::hover(*card, [card,scale]{
                card->setFocused(true);
                card->setScale(1.23f*scale);
                card->setLocalZOrder(5);
            }, [card,scale]{
                card->setFocused(false);
                card->setScale(scale);
                card->setLocalZOrder(0);
            });
            const int row=static_cast<int>(i)/columns;
            const int onRow=std::min(columns,total-row*columns);
            const float x=(size.width-280)*.5f+(i%columns-(onRow-1)*.5f)*gap;
            card->setPosition({x,top-row*step});
            scroll->addChild(card);
        }
        if (cards.empty()) {
            TOOLKITS::addPanel(*overlay,{960,540},{472,265});
            TOOLKITS::addArt(*overlay,"hud/battle/discard.png",{960,577},{120,120});
            TOOLKITS::addLabel(*overlay,"牌堆为空",30,{960,474},TOOLKITS::TEXT_COLOR,true);
        }
        enableWheel(*scroll);
        scroll->jumpToTop();
    }
};
