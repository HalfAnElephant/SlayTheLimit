# Cocos2d-x 4.0 Quick Start

跟着 SlayTheLimit 的 C++ 模板做一遍，你会先让窗口里的图片动起来，再写一个自己的 `PlayerSprite` 类，把它接入游戏，最后用一个独立的 `BattleScene` 作为首屏。会读变量、函数和 `if` 就可以开始。

**第一次读**，先做第 1 到第 3 节，每次只改一小段，运行后对照预期现象。**已经能让图片动起来**，可以直接做第 4 节的完整例子。

- [1. 跑起来并改一行文字](#1-先跑起原来的游戏)
- [2. 看懂场景、节点和类](#2-认识-scenenode-和-sprite)
- [3. 让现有图片移动和变换](#3-先用现有图片练习移动和变换)
- [4. 编写自定义 Sprite 并接入游戏](#4-实现自己的-playersprite)
- [5. 创建场景和按钮切换](#5-把精灵放进自己的场景)
- [6. 常用函数速查](#6-常用函数速查)
- [7. 按现象排查](#7-按现象排查)

## 1. 先跑起原来的游戏

团队默认用 **Windows + Visual Studio 2022**。安装「使用 C++ 的桌面开发」工作负载后，在项目根目录运行：

```powershell
cmake -S . -B win-build -G "Visual Studio 17 2022" -A Win32
```

打开 `win-build/SlayTheLimit.sln`。在解决方案资源管理器里右键 `SlayTheLimit`，设为启动项目，选择 `Debug` 和 `Win32`，按 `F5`。已配置 Cocos Console 的 Mac 可以在 VS Code 终端运行 `cocos run -p mac`。[其他构建步骤](../CONTRIBUTING.md)

第一次运行应能看到 `Hello World`、一张图片和右下角的关闭按钮。接下来会用到这几个地方：

| 位置 | 用途 |
| --- | --- |
| [Classes/](../Classes/) | 游戏自己写的 C++ 类，例如角色和场景 |
| [Resources/](../Resources/) | 图片、字体和音效 |
| [CMakeLists.txt](../CMakeLists.txt) | 记录需要编译的文件，供 Windows 和 macOS 共用 |
| [AppDelegate.cpp](../Classes/AppDelegate.cpp) | 配置窗口，启动游戏的第一个场景 |
| [HelloWorldScene.cpp](../Classes/HelloWorldScene.cpp) | 搭建当前首屏，创建文字、图片和关闭按钮 |

### 第一个改动：把标题改成 Battle Demo

在 `Classes/HelloWorldScene.cpp` 搜索 `Label::createWithTTF`，把创建标题的那一行换成下面的写法。保留后面的 `if (label == nullptr)` 和 `addChild`。

```cpp
// 三个参数依次是显示的文字、字体文件、字号。
auto label = Label::createWithTTF("Battle Demo", "fonts/Marker Felt.ttf", 24);
```

保存并重新运行。**你应该看到**窗口上方变成 `Battle Demo`，其余内容照常显示。可以继续把 `24` 改成 `32`，看字号如何变化。

## 2. 认识 Scene、Node 和 Sprite

启动时，`AppDelegate` 调用 `HelloWorld::createScene()` 创建首屏，再用 `director->runWithScene(scene)` 启动它。首屏里的东西按父子关系挂成一棵树：

```text
HelloWorld（当前 Scene）
├── Sprite（图片）
├── Label（文字）
└── Menu（菜单）
    └── MenuItemImage（关闭按钮）
```

| 名称 | 用途 |
| --- | --- |
| `Director` | 启动和切换场景，提供可见区域的大小 |
| `Scene` | 装下某一屏的内容，例如主菜单或战斗 |
| `Node` | 节点的基础类型，提供位置、缩放、旋转和子节点等能力 |
| `Sprite` | 带着一张图片的节点，可以用来显示角色、卡牌图案或背景 |
| `Label` | 显示文字的节点，例如血量。文字变化时可用 `setString(...)` |

创建节点后，用 `addChild(...)` 把它挂到当前场景或场景中的节点下。子节点的位置以父节点为基准。比如把几张卡牌挂到同一个手牌区节点，移动手牌区时卡牌会一起移动。对于同一个父节点，模板用 `addChild(sprite, 0)` 和 `addChild(label, 1)`，让文字画在图片上面。[官方文档：场景与节点树](https://docs.cocos2d-x.org/cocos2d-x/v4/en/basic_concepts/scene.html)

把创建图片的过程记成三个动作：**创建 → 设置 → 加入**。创建时告诉引擎用哪张图，设置时告诉它放在哪里，加入时告诉场景把这个对象画出来。

### 看懂示例里的 C++ 写法

- **类和对象。** `PlayerSprite` 是你写的类。每次成功调用 `PlayerSprite::create()` 都会得到一个对象。同一个类可以创建两个精灵，它们可以各自站在不同位置。
- **继承。** `class PlayerSprite : public cocos2d::Sprite` 表示 `PlayerSprite` 是你定义的一种 `Sprite`，因此可以直接使用引擎已有的 `setPosition(...)`、`setScale(...)` 等函数。
- **指针和箭头。** `auto player = PlayerSprite::create();` 里，编译器会把 `player` 推断为 `PlayerSprite*`。它指向刚创建的对象。通过 `player->setPosition(...)` 操作这个对象。指针可能是 `nullptr`，用箭头调用前要确认创建成功。
- **头文件和实现文件。** `.h` 里声明类和它有哪些函数，`.cpp` 里写函数的具体步骤。`#include "PlayerSprite.h"` 让调用处看到声明。`void PlayerSprite::startFloating()` 中的 `PlayerSprite::` 表示这个函数属于该类。
- **this。** 在 `HelloWorld::init()` 中，`this` 指当前这个场景。`this->addChild(sprite)` 把图片加到它下面。

### 有哪些函数需要自己写

| 写法 | 用途 |
| --- | --- |
| `bool init() override` | 自定义场景或精灵的初始化。加载图片、设置初始属性或添加子节点。成功返回 `true`，失败返回 `false`。 |
| `CREATE_FUNC(类名)` | 为你生成无参数的静态 `create()`。它会创建对象并调用 `init()`，初始化失败时返回 `nullptr`。 |
| `static cocos2d::Scene* createScene()` | 当前模板封装首屏创建时用的函数。可选，新的场景也可以直接调用自己的 `create()`。 |
| `void update(float dt) override` | 需要每帧更新某项逻辑时再写，并用 `scheduleUpdate()` 开启。`dt` 是距上次更新的秒数。 |
| `schedule(回调, 间隔, 名称)` | 隔一段时间做一次事情，例如每半秒改变图片的位置。 |

`override` 让编译器帮你检查函数签名。自定义场景的 `init()` 先检查 `Scene::init()`，自定义精灵则可以用 `Sprite::initWithFile(...)` 初始化并加载图片。通过 `create()` 创建的对象使用引擎的引用计数，把它加到场景后父节点会持有它，调用处无需手动 `delete`。[官方文档：Node](https://docs.cocos2d-x.org/api-ref/cplusplus/V4.0/d3/d82/classcocos2d_1_1_node.html)

第一次只要记住：自己写 `init()`，在类声明中放 `CREATE_FUNC(...)`，外部用 `create()`。每创建一个对象，引擎会为它执行一次初始化。重复做的事再用动作、定时回调或每帧更新。

## 3. 先用现有图片练习移动和变换

在 [HelloWorldScene.cpp](../Classes/HelloWorldScene.cpp) 中找到 `Sprite::create("HelloWorld.png")`。接下来的练习都在它创建成功的 `else` 分支里做。这个分支里已经有给图片设置初始位置和把图片加到场景的代码。

`Vec2(x, y)` 表示一对坐标。在这个场景中，x 增大向右，y 增大向上。`visibleSize.width`、`visibleSize.height` 是可见区域的宽和高，`origin` 是区域的左下角。要找水平中心，从左下角的 x 坐标向右走半个宽度。

### 示例 A：图片向右偏一点，并缩小一半

在创建图片成功的 `else` 里，用下面的代码替换原来的 `sprite->setPosition(...)`，保留紧随其后的 `this->addChild(sprite, 0);`。

```cpp
// 先算出画面中心的坐标。
float centerX = origin.x + visibleSize.width * 0.5f;
float centerY = origin.y + visibleSize.height * 0.5f;

// x 加 40，y 保持不变，所以只向右移动。
sprite->setPosition(Vec2(centerX + 40.0f, centerY));
sprite->setScale(0.5f); // 宽和高都变成原来的一半。
```

**你应该看到**图片出现在画面中心偏右的位置，大小变成原来的一半。这里设置的是初始位置，第一帧就会出现在那里。常见的旋转、翻转和透明度写法可直接查[第 6 节](#6-常用函数速查)。

**锚点**是图片内部用来定位、缩放和旋转的点。Sprite 默认用图片中心 `(0.5, 0.5)`。先调用 `sprite->setAnchorPoint(Vec2(0.0f, 0.0f));`，再把位置设为 `(100, 80)`，对准这个坐标的就会是图片的左下角。锚点用的是图片内部的比例，位置用的是父节点坐标。[官方文档：Sprite 变换](https://docs.cocos2d-x.org/cocos2d-x/v4/en/sprites/manipulation.html)

### 示例 B：用 Action 平滑移动

先恢复图片原有的初始位置，再在 `this->addChild(sprite, 0);` 后加：

```cpp
// 创建一个半秒内向右移 40 个单位的动作，y 方向不移动。
auto slide = MoveBy::create(0.5f, Vec2(40.0f, 0.0f));
sprite->runAction(slide); // 把动作交给图片播放。
```

`MoveBy::create(...)` 准备一个动作，`runAction(...)` 才开始播放。**你应该看到**图片从初始位置滑到右边，然后停下。

`MoveBy` 接收相对位移，`MoveTo` 接收目标坐标。旋转和缩放也有对应的动作，例如 `RotateBy`、`ScaleTo`。[官方文档：基础动作](https://docs.cocos2d-x.org/cocos2d-x/v4/en/actions/basic.html)

### 示例 C：用 schedule 每隔一段时间更新一次

把示例 B 的两行代码换成下面的定时任务：

```cpp
// 这个大括号中的代码会由引擎每隔 0.5 秒调用一次。
sprite->schedule([sprite, origin, visibleSize](float) {
    // 算出可见区域横向的中点、四分之一处和四分之三处。
    const float centerX = origin.x + visibleSize.width * 0.5f;
    const float leftX = origin.x + visibleSize.width * 0.25f;
    const float rightX = origin.x + visibleSize.width * 0.75f;

    // 现在在左边就跳到右边，否则跳到左边。
    if (sprite->getPositionX() < centerX)
    {
        sprite->setPositionX(rightX);
    }
    else
    {
        sprite->setPositionX(leftX);
    }
}, 0.5f, "moveSprite");
```

方括号让回调保存这三个变量的值。参数列表里的 `float` 是引擎传入的时间参数，这里用不到，所以省略了参数名。`0.5f` 是间隔秒数，`"moveSprite"` 是任务名称，可以用 `sprite->unschedule("moveSprite")` 停止。先让 `init()` 注册任务并返回，引擎才有机会绘制画面和调用回调。把 `while (true)` 放进 `init()` 会让启动卡在第一帧之前。[官方文档：Node::schedule](https://docs.cocos2d-x.org/api-ref/cplusplus/v4x/d3/d82/classcocos2d_1_1_node.html)

**你应该看到**图片在左边和右边交替出现，中间没有滑动过程。这里的回调可以先理解成「把一段代码交给引擎，等到时间再来执行」。

### 示例 D：延迟一次，再缩小并淡出

移除示例 C 的代码。在同一个位置加入：

```cpp
sprite->scheduleOnce([sprite](float) {
    auto shrink = ScaleTo::create(0.4f, 0.5f); // 用 0.4 秒缩到原始大小的一半。
    auto fadeOut = FadeOut::create(0.4f);       // 用 0.4 秒变为全透明。

    // 依次执行两个动作。nullptr 表示列表结束。
    sprite->runAction(Sequence::create(shrink, fadeOut, nullptr));
}, 1.0f, "hideSprite"); // 等 1 秒执行一次。
```

**你应该看到**图片先停留 1 秒，再缩小并淡出。做完这一节后，下一节会替换原有图片代码，这些练习也会一起移除。

## 4. 实现自己的 PlayerSprite

只显示一张图片时，直接用 `Sprite::create(...)` 就够了。如果角色要有自己的行为，例如「开始浮动」，可以把行为写在 `PlayerSprite` 里。先复用现有图片，通过后再换自己的素材。

这一节需要做四件事。先创建头文件和实现文件，再把它们登记到 CMake，最后回到场景里创建一个对象。

### 新建 Classes/PlayerSprite.h

```cpp
#pragma once

#include "cocos2d.h"

class PlayerSprite : public cocos2d::Sprite
{
public:
    bool init() override; // 初始化一张图片，为角色设定初始外观。
    void startFloating(); // 场景可以调用它，让当前角色开始浮动。

    CREATE_FUNC(PlayerSprite); // 提供 PlayerSprite::create()。
};
```

`#pragma once` 避免同一个头文件在一次编译中被重复展开。`public:` 下面的函数可以从其他类调用。这里自己实现 `init()` 和 `startFloating()`，宏负责生成 `create()`。

### 新建 Classes/PlayerSprite.cpp

```cpp
#include "PlayerSprite.h"

bool PlayerSprite::init()
{
    // 让引擎先把这个对象初始化为一个能显示 HelloWorld.png 的 Sprite。
    if (!cocos2d::Sprite::initWithFile("HelloWorld.png"))
    {
        return false; // 让 create() 告诉调用者这次创建失败。
    }

    setScale(0.5f); // 这里操作的是正在初始化的角色对象。
    return true;
}

void PlayerSprite::startFloating()
{
    // 在当前位置的基础上，半秒内向上移 20。
    auto rise = cocos2d::MoveBy::create(0.5f, cocos2d::Vec2(0.0f, 20.0f));
    auto fall = rise->reverse(); // 生成一个向下移 20 的反向动作。
    auto cycle = cocos2d::Sequence::create(rise, fall, nullptr);

    // 播放完整的一上一下，并反复重播。
    runAction(cocos2d::RepeatForever::create(cycle));
}
```

`init()` 加载图片并设定初始大小。浮动时先在半秒内上移 20 个单位，再用反向动作移回去。`Sequence` 依次播完两个动作，`nullptr` 标记列表结束，`RepeatForever` 让它循环。每个角色创建后调用一次 `startFloating()` 即可。[官方文档：动作序列与重复](https://docs.cocos2d-x.org/cocos2d-x/v4/en/actions/sequences.html)

如果把自己的图片放在 `Resources/sprites/player.png`，就在 `initWithFile(...)` 里写 `"sprites/player.png"`。路径从资源根目录算起，文件名大小写要一致。

在类自己的函数里，`setScale(0.5f)` 等同于 `this->setScale(0.5f)`。在场景里，`this` 指的是场景，所以调用者会写 `player->setScale(...)` 来指定要操作的精灵。

### 把新文件加进构建

打开根目录的 [CMakeLists.txt](../CMakeLists.txt)，在原有列表加入这两个文件：

```cmake
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/HelloWorldScene.cpp
     Classes/PlayerSprite.cpp
     )
list(APPEND GAME_HEADER
     Classes/AppDelegate.h
     Classes/HelloWorldScene.h
     Classes/PlayerSprite.h
     )
```

`#include` 让调用者看到声明，`GAME_SOURCE` 让 CMake 编译函数的实现。两步都要做。Visual Studio 如果还没显示新增文件，重新执行第 1 节的 CMake 配置命令，再重新打开或加载解决方案。

### 从 HelloWorld 创建 PlayerSprite

在 `HelloWorldScene.cpp` 顶部加入 `#include "PlayerSprite.h"`。找到从 `// 加载 HelloWorld.png` 开始到 `return true;` 之前的原有图片代码段，把这一整段换成：

```cpp
// 创建角色，先确认图片加载成功。
auto player = PlayerSprite::create();
if (player == nullptr)
{
    problemLoading("HelloWorld.png");
    return false;
}

// 场景决定把角色放在哪，角色自己负责怎么动。
player->setPosition(Vec2(origin.x + visibleSize.width * 0.5f,
                         origin.y + visibleSize.height * 0.5f));
this->addChild(player, 0); // 挂到当前场景。
player->startFloating();   // 从角色当前位置开始播放动作。
```

保留 `init()` 最后的 `return true;`。

**你应该看到**窗口仍有原来的文字和关闭按钮，中间的图片缩小并上下浮动。试着把上移幅度从 `20.0f` 改为 `40.0f`，再把动作时长从 `0.5f` 改为 `1.0f`，分别观察高度和速度。

### 加一只同类型的精灵

想看清「一个类能创建多个对象」，可以在刚才的 `player->startFloating();` 后、`return true;` 前加上：

```cpp
// 调用第二次 create()，得到另一个独立对象。
auto secondPlayer = PlayerSprite::create();
if (secondPlayer != nullptr)
{
    // 以第一个角色的位置为参考，往左放 120 个单位。
    secondPlayer->setPosition(player->getPosition() + Vec2(-120.0f, 0.0f));
    secondPlayer->setScale(0.35f);
    secondPlayer->setFlippedX(true);
    this->addChild(secondPlayer, 0);
}
```

**你应该看到**左边多了一张较小的镜像图。它会站在原地，因为你只对第一张图调用了 `startFloating()`。

## 5. 把精灵放进自己的场景

接下来把同一个 `PlayerSprite` 放进 `BattleScene`。这个场景只负责摆放角色和开始播放动作，角色怎么浮动仍由 `PlayerSprite.cpp` 决定。

### 新建 Classes/BattleScene.h

```cpp
#pragma once

#include "cocos2d.h"

class BattleScene : public cocos2d::Scene
{
public:
    bool init() override; // 在这里布置战斗画面。

    CREATE_FUNC(BattleScene);
};
```

### 新建 Classes/BattleScene.cpp

```cpp
#include "BattleScene.h"
#include "PlayerSprite.h"

bool BattleScene::init()
{
    // 先完成引擎的场景初始化。
    if (!cocos2d::Scene::init())
    {
        return false;
    }

    auto player = PlayerSprite::create();
    if (player == nullptr)
    {
        return false;
    }

    // 用可见区域的范围计算角色出生位置。
    auto director = cocos2d::Director::getInstance();
    const auto origin = director->getVisibleOrigin();
    const auto size = director->getVisibleSize();

    player->setPosition(cocos2d::Vec2(origin.x + size.width * 0.5f,
                                      origin.y + size.height * 0.5f));
    addChild(player);         // 此时 this 就是 BattleScene。
    player->startFloating();   // 复用前一节实现的角色动作。

    return true;
}
```

把 `Classes/BattleScene.cpp` 加到 `GAME_SOURCE`，把 `Classes/BattleScene.h` 加到 `GAME_HEADER`。然后在 [AppDelegate.cpp](../Classes/AppDelegate.cpp) 中，把 `#include "HelloWorldScene.h"` 换成 `#include "BattleScene.h"`，把创建和启动首屏的代码换成：

```cpp
// create() 会自动调用 BattleScene::init()。
auto scene = BattleScene::create();
if (scene == nullptr)
{
    return false;
}

director->runWithScene(scene); // 游戏启动时，用它运行第一个场景。
```

**你应该看到**启动后直接进入 `BattleScene`，窗口中只有一只浮动的精灵和引擎自带的调试统计。可以通过窗口自己的关闭按钮退出。

### 改成点击开始按钮才进入战斗

这个例子保留 `BattleScene` 和 CMake 的新文件登记。把 `AppDelegate.cpp` 的头文件和首屏创建恢复为原来的 `HelloWorldScene.h` 和 `HelloWorld::createScene()`。再在 `HelloWorldScene.cpp` 顶部加入 `#include "BattleScene.h"`，把下面的代码放在 `HelloWorld::init()` 最后的 `return true;` 前：

```cpp
// 先为按钮创建一个文字节点。
auto startLabel = Label::createWithTTF("Start Battle", "fonts/Marker Felt.ttf", 24);
if (startLabel == nullptr)
{
    return false;
}

// 大括号中的代码等到按钮被点击才会执行。
auto startItem = MenuItemLabel::create(startLabel, [](Ref*) {
    auto battle = BattleScene::create();
    if (battle != nullptr)
    {
        Director::getInstance()->replaceScene(battle);
    }
});

// 菜单负责显示按钮，把菜单放在画面靠下的位置。
auto startMenu = Menu::create(startItem, nullptr);
startMenu->setPosition(Vec2(origin.x + visibleSize.width * 0.5f,
                            origin.y + visibleSize.height * 0.15f));
this->addChild(startMenu, 2);
```

**你应该看到**启动后先显示 `HelloWorld`，点击 `Start Battle` 后再进入战斗。启动第一个场景时用 `runWithScene`。此时游戏已经在运行，所以按钮用 `replaceScene` 切换过去。[官方文档：Director](https://docs.cocos2d-x.org/cocos2d-x/v4/en/basic_concepts/director.html)

## 6. 常用函数速查

### Sprite 的外观与位置

下表假设 `sprite` 已创建成功。形如 `get...` 的函数用来读当前值，`set...` 用来修改值。

| 想做什么 | 常用写法 | 说明 |
| --- | --- | --- |
| 加载图片 | `Sprite::create("HelloWorld.png")` | 静态创建函数。通常搭配空指针检查 |
| 读取位置 | `sprite->getPosition()` | 得到父节点坐标系下的 `Vec2` |
| 立即移动 | `sprite->setPosition(Vec2(100, 80))` | 把锚点放到 `(100, 80)` |
| 只改变横坐标 | `sprite->setPositionX(sprite->getPositionX() + 20)` | 向右挪 20，纵坐标保持原样 |
| 缩放 | `sprite->setScale(0.5f)` | 宽、高缩到一半。单独缩放可用 `setScaleX` 或 `setScaleY` |
| 旋转 | `sprite->setRotation(20.0f)` | 把当前角度设为 20 度 |
| 调整锚点 | `sprite->setAnchorPoint(Vec2(0, 0))` | 以图片左下角作为定位与旋转基准 |
| 水平或垂直翻转 | `sprite->setFlippedX(true)`、`sprite->setFlippedY(true)` | 常用于切换角色朝向 |
| 调整透明度 | `sprite->setOpacity(128)` | 0 全透明，255 不透明 |
| 隐藏或显示 | `sprite->setVisible(false)`、`sprite->setVisible(true)` | 保留节点，切换是否绘制 |
| 换一张图片 | `sprite->setTexture("CloseNormal.png")` | 路径相对于资源目录 |
| 读取尺寸 | `sprite->getContentSize()` | 得到缩放前的宽高。要在父节点坐标下取包围矩形，可以用 `getBoundingBox()` |

### 动作与定时

| 想做什么 | 常用写法 |
| --- | --- |
| 平滑移到指定坐标 | `sprite->runAction(MoveTo::create(0.5f, Vec2(100, 80)))` |
| 从当前位置平滑移动 | `sprite->runAction(MoveBy::create(0.5f, Vec2(40, 0)))` |
| 依次播放动作 | `sprite->runAction(Sequence::create(first, second, nullptr))` |
| 反复播放一组动作 | `sprite->runAction(RepeatForever::create(cycle))` |
| 停止节点上的所有动作 | `sprite->stopAllActions()` |
| 每隔一段时间调用一段代码 | `sprite->schedule(callback, 0.5f, "task")` |
| 等一会儿执行一次 | `sprite->scheduleOnce(callback, 1.0f, "task")` |
| 停止一个定时任务 | `sprite->unschedule("task")` |

一次变更属性用 `setPosition` 等函数，有起点、终点和时长的过渡用 Action，有条件判断或周期性操作用 `schedule`。每帧逻辑可以写在 `update(float dt)` 里。比如速度为每秒 80 个单位，这一帧就移动 `80.0f * dt` 个单位。

### Scene 的子节点与生命周期

| 想做什么 | 常用函数 | 在哪里用 |
| --- | --- | --- |
| 创建自己的场景 | `BattleScene::create()` | 启动游戏或点击切换按钮时 |
| 设置场景初始内容 | `init()` | 场景类的实现文件。先调用 `Scene::init()` |
| 把一个节点放进场景 | `addChild(node, 1)` | 场景里。第二个参数是同级绘制顺序，可以省略 |
| 改变同级顺序 | `node->setLocalZOrder(2)` | 需要把节点画在其他同级节点前面时 |
| 按名字找节点 | `node->setName("player")`、`getChildByName("player")` | 对直接子节点查找，找不到返回 `nullptr` |
| 移除节点 | `node->removeFromParent()` | 例如把用完的特效移出场景。移除后应避免继续用该旧指针 |
| 进入与离开时做额外操作 | `onEnter()`、`onExit()` | 需要处理场景进出时才覆写，并调用对应的基类函数。一个对象可能进入或离开多次 |
| 启动第一个场景 | `director->runWithScene(scene)` | `AppDelegate` |
| 替换当前场景 | `director->replaceScene(scene)` | 已有运行场景，例如开始按钮的回调 |
| 取得当前场景 | `director->getRunningScene()` | 确认当前运行的是哪个场景 |

Sprite 的图片专用方法由 `Sprite` 提供。位置、节点关系、动作与定时函数大多来自基础类 `Node`，同样可以用在场景、精灵或文字等节点上。[官方 API：Sprite](https://docs.cocos2d-x.org/api-ref/cplusplus/v4x/d3/d5c/classcocos2d_1_1_sprite.html) · [官方 API：Node](https://docs.cocos2d-x.org/api-ref/cplusplus/V4.0/d3/d82/classcocos2d_1_1_node.html)

## 7. 按现象排查

| 现象 | 先检查什么 |
| --- | --- |
| 找不到 `PlayerSprite.h` | 文件是否在 `Classes/`，名字是否与 `#include` 一致 |
| Windows 报 `LNK2019` 或 macOS 报 `Undefined symbols` | 实现文件是否写进 `GAME_SOURCE`，实现中的函数名和参数是否与头文件一致 |
| `create()` 返回 `nullptr` | 在 `init()` 里看哪个步骤返回 `false`。加载失败时检查路径、文件名大小写和资源目录 |
| 编译成功但看不到图片 | 检查 `addChild`、坐标、透明度和同级节点的绘制顺序 |
| 窗口启动时卡住 | 检查 `init()` 或其他启动回调中有没有不退出的循环 |
| 图片能看见但不动 | 检查是否调用了 `startFloating()` 或 `runAction(...)`，以及是否有其他代码在重复设置坐标 |

以后加卡牌、敌人或其他道具时，可以照这个顺序做：**先确认资源能加载，再让对象出现在场景里，最后加动作和交互。** 每完成一步就运行一次，出现问题时能先检查刚加的那一小段代码。
