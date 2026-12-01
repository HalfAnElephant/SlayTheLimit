#include "StartScene.h"

#include <algorithm>

#include "RunScene.h"

USING_NS_CC;

Scene* StartScene::createScene() {
    return StartScene::create();
}

bool StartScene::init() {
    if (!Scene::init()) {
        return false;
    }

    auto director = Director::getInstance();
    const auto size = director->getVisibleSize();
    const auto origin = director->getVisibleOrigin();
    const float centerX = origin.x + size.width / 2;
    // 设置背景颜色
    addChild(
        LayerColor::create(Color4B(19, 26, 39, 255), size.width, size.height));

    auto title = Label::createWithSystemFont("Slay The Limit", "Arial", 30);
    title->setPosition(centerX, origin.y + size.height * 0.89f);
    addChild(title);

    const auto& role = getRole(RoleID::DeepSeek);
    auto preview = Label::createWithSystemFont("请选择出战角色", "Arial", 20);
    preview->setPosition(centerX, origin.y + size.height * 0.32f);
    addChild(preview);

    if (auto portrait = Sprite::create(role.getSpritePath())) {
        const auto image = portrait->getContentSize();
        portrait->setScale(std::min(245.f / image.width, 175.f / image.height));
        portrait->setPosition(centerX, origin.y + size.height * 0.62f);
        addChild(portrait);
    }

    const auto roleId = role.getId();
    auto confirm = MenuItemLabel::create(
        Label::createWithSystemFont("确认出战", "Arial", 23),
        [director, roleId](Ref* sender) {
            if (auto scene = RunScene::createScene(RunState(roleId))) {
                static_cast<MenuItemLabel*>(sender)->setEnabled(false);
                director->replaceScene(scene);
            }
        });
    confirm->setPosition(centerX, origin.y + size.height * 0.17f);
    confirm->setEnabled(false);

    auto selectRole = MenuItemLabel::create(
        Label::createWithSystemFont(role.getName(), "Arial", 26),
        [&role, preview, confirm](Ref*) {
            preview->setString(
                "额度 " + std::to_string(role.getMaxQuota()) + "  ·  起始牌 " +
                std::to_string(role.getStartingDeck().size()) + " 张");
            confirm->setEnabled(true);
        });
    selectRole->setPosition(centerX, origin.y + size.height * 0.42f);

    auto menu = Menu::create(selectRole, confirm, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu);
    return true;
}
