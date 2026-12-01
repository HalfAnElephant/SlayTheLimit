#include "BattleScene.h"

#include <new>

#include "RunScene.h"
#include "StartScene.h"

USING_NS_CC;

BattleScene::BattleScene(const RunState& run) : run(run), battle(run) {}

Scene* BattleScene::createScene(const RunState& run) {
    auto scene = new (std::nothrow) BattleScene(run);
    if (scene && scene->init()) {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool BattleScene::init() {
    if (!Scene::init()) {
        return false;
    }
    redraw();
    return true;
}

void BattleScene::redraw() {
    if (view) {
        view->setVisible(false);
        view->removeFromParent();
    }
    const auto director = Director::getInstance();
    const Size size = director->getVisibleSize();

    view = Node::create();  // 设立页面总节点
    view->setPosition(director->getVisibleOrigin());
    addChild(view);
    view->addChild(LayerColor::create(Color4B(19, 26, 39, 255), size.width,
                                      size.height));  // 设定背景色

    auto label = [this](const std::string& text, float x, float y,
                        int fontSize) {
        auto node = Label::createWithSystemFont(text, "Arial", fontSize);
        node->setPosition(x, y);
        view->addChild(node);
    };

    auto menu = Menu::create();
    menu->setPosition(Vec2::ZERO);
    view->addChild(menu, 1);
    auto button = [menu](const std::string& text, float x, float y, float width,
                         float height, const ccMenuCallback& action,
                         bool enabled = true, bool highlighted = false) {
        auto face = LayerColor::create(
            highlighted ? Color4B(52, 106, 116, 255) : Color4B(42, 57, 78, 255),
            width, height);  // 按钮背景色
        auto title = Label::createWithSystemFont(text, "Arial", 19);
        title->setAlignment(TextHAlignment::CENTER);
        title->setPosition(width / 2, height / 2);
        face->addChild(title);
        if (!enabled) {
            title->setOpacity(125);
        }
        auto item = MenuItemSprite::create(face, nullptr, action);
        item->setPosition(x, y);
        item->setEnabled(enabled);
        menu->addChild(item);
    };

    const float width = size.width;
    const float height = size.height;
    const auto& player = battle.getPlayer();
    const auto& enemy = battle.getEnemy();
    const bool active = battle.getOutcome() == BattleOutcome::Ongoing;

    label("第 " + std::to_string(battle.getTurn()) + " 回合   ·   算力 " +
              std::to_string(battle.getEnergy()) + "/3",
          width / 2, height * 0.92f, 26);

    const auto& role = run.getRole();
    label(role.getName() + "   ·   额度 " + std::to_string(player.getQuota()) +
              "/" + std::to_string(run.getMaxQuota()) + "   ·   缓存 " +
              std::to_string(player.getCache()),
          width * 0.27f, height * 0.76f, 22);
    if (auto portrait = Sprite::create(role.getSpritePath())) {
        const auto original = portrait->getContentSize();
        portrait->setScale(
            std::min(180.f / original.width, 100.f / original.height));
        portrait->setPosition(width * 0.27f, height * 0.63f);
        view->addChild(portrait);
    }
    button(
        std::string(battle.getEnemyName()) + "   ·   额度 " +
            std::to_string(enemy.getQuota()) + "\n缓存 " +
            std::to_string(enemy.getCache()),
        width * 0.73f, height * 0.71f, width * 0.33f, 70,
        [this](Ref*) {
            if (selected >= 0 &&
                battle.play(static_cast<std::size_t>(selected), true)) {
                selected = -1;
                redraw();
            }
        },
        active && selected >= 0);
    if (active) {
        const auto& intent = battle.getEnemyIntent();
        label("意图 · 攻击我方 " + std::to_string(intent.damage) +
                  (intent.addsNoise ? " ＋ 请求噪声" : ""),
              width * 0.73f, height * 0.60f, 18);
    }

    label(battle.getLog(), width / 2, height * 0.50f, 19);
    if (!active) {
        const bool won = battle.getOutcome() == BattleOutcome::Victory;
        label(won ? "战斗胜利" : "额度耗尽", width / 2, height * 0.35f, 32);
        button(won ? "查看战斗奖励" : "返回选角", width / 2, height * 0.18f,
               210, 52, [this](Ref*) { finish(); });
        return;
    }

    label("抽牌堆 " + std::to_string(battle.getDrawCount()) + "   ·   弃牌堆 " +
              std::to_string(battle.getDiscardCount()) +
              (selected >= 0 ? "   ·   点击敌人确认目标" : ""),
          width / 2, height * 0.41f, 18);

    for (std::size_t i = 0; i < battle.getHand().size(); ++i) {
        const auto& card = battle.getHand()[i];
        const auto& config = getCardConfig(card);
        const bool attacks = config.effect == CardEffect::Attack;
        const bool isSelected = selected == static_cast<int>(i);
        std::string detail = "无法打出";
        if (config.effect != CardEffect::Unplayable) {
            const int amount = config.getAmount(card);
            detail = std::to_string(config.cost) + " 算力 · " +
                     std::to_string(amount) + (attacks ? " 伤害" : " 缓存");
        }
        button(
            std::string(config.name) + "\n" + detail,
            width * (0.14f + 0.18f * i), height * 0.26f, width * 0.17f, 88,
            [this, i, attacks](Ref*) {
                if (attacks) {
                    selected = static_cast<int>(i);
                } else {
                    if (!battle.play(i, false)) {
                        return;
                    }
                    selected = -1;
                }
                redraw();
            },
            battle.canPlay(i), isSelected);
    }

    button(
        "取消目标", width * 0.35f, height * 0.09f, 150, 43,
        [this](Ref*) {
            selected = -1;
            redraw();
        },
        selected >= 0);
    button("结束回合", width * 0.65f, height * 0.09f, 150, 43, [this](Ref*) {
        selected = -1;
        battle.endTurn();
        redraw();
    });
}

void BattleScene::finish() {
    auto director = Director::getInstance();
    if (battle.getOutcome() == BattleOutcome::Victory) {
        // If creating the next scene fails, keep the original result available
        // to retry.
        auto updated = run;
        if (updated.submitVictory(run.getNodeIndex(), battle.getOutcome(),
                                  battle.getPlayer().getQuota())) {
            if (auto scene = RunScene::createScene(std::move(updated))) {
                director->replaceScene(scene);
            }
        }
    } else if (battle.getOutcome() == BattleOutcome::Defeat) {
        if (auto scene = StartScene::createScene()) {
            director->replaceScene(scene);
        }
    }
}
