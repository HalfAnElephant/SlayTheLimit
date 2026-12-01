#include "RunScene.h"

#include <new>
#include <utility>

#include "BattleScene.h"
#include "StartScene.h"

USING_NS_CC;

RunScene::RunScene(RunState runState) : runState(std::move(runState)) {}

Scene* RunScene::createScene(RunState runState) {
    auto scene = new (std::nothrow) RunScene(std::move(runState));
    if (scene && scene->init()) {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool RunScene::init() {
    if (!Scene::init()) {
        return false;
    }

    const auto director = Director::getInstance();
    const auto size = director->getVisibleSize();
    const auto origin = director->getVisibleOrigin();
    const float centerX = origin.x + size.width / 2;
    addChild(
        LayerColor::create(Color4B(19, 26, 39, 255), size.width, size.height));

    auto label = [this, centerX, origin, size](const std::string& text, float y,
                                               int fontSize) {
        auto node = Label::createWithSystemFont(text, "Arial", fontSize);
        node->setPosition(centerX, origin.y + size.height * y);
        addChild(node);
    };
    auto menu = Menu::create();
    menu->setPosition(Vec2::ZERO);
    addChild(menu);
    auto button = [menu, origin, size](const std::string& text, float x,
                                       float y,
                                       const ccMenuCallback& callback) {
        auto title = Label::createWithSystemFont(text, "Arial", 22);
        title->setColor(Color3B(143, 216, 223));
        auto item = MenuItemLabel::create(title, callback);
        item->setPosition(origin.x + size.width * x,
                          origin.y + size.height * y);
        menu->addChild(item);
    };

    label("请求入口   ·   " + runState.getRole().getName(), 0.83f, 32);
    label("额度 " + std::to_string(runState.getCurrentQuota()) + "/" +
              std::to_string(runState.getMaxQuota()) + "   ·   牌组 " +
              std::to_string(runState.getKeepCard().size()) + " 张   ·   " +
              std::to_string(runState.getCredits()) + " Credits",
          0.71f, 21);

    if (runState.hasReward()) {
        const auto* node = runState.getNode();
        label("战斗奖励   ·   已获得 " + std::to_string(node->credits) +
                  " Credits",
              0.55f, 24);
        auto claim = [this, director](int index) {
            auto updated = runState;
            if (updated.finishReward(index)) {
                if (auto scene = RunScene::createScene(std::move(updated))) {
                    director->replaceScene(scene);
                }
            }
        };
        for (std::size_t i = 0; i < node->rewards.size(); ++i) {
            const auto& config = getCardConfig(Card(node->rewards[i]));
            const auto effect =
                config.effect == CardEffect::Attack ? "伤害" : "缓存";
            button(std::string(config.name) + "\n" +
                       std::to_string(config.cost) + " 算力 · " +
                       std::to_string(config.amount) + " " + effect,
                   0.23f + 0.27f * i, 0.39f,
                   [claim, i](Ref*) { claim(static_cast<int>(i)); });
        }
        button("跳过选牌", 0.5f, 0.25f, [claim](Ref*) { claim(-1); });
    } else if (const auto* node = runState.getNode()) {
        button(node->label, 0.5f, 0.49f, [this, director](Ref*) {
            if (auto scene = BattleScene::createScene(runState)) {
                director->replaceScene(scene);
            }
        });
    } else {
        label("联调路线完成", 0.49f, 30);
    }

    button("重新开局", 0.5f, 0.12f, [director](Ref*) {
        if (auto scene = StartScene::createScene()) {
            director->replaceScene(scene);
        }
    });
    return true;
}
