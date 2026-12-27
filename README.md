<div align="center">

# SLAY THE LIMIT · 斩限尖塔

**每一次回答都有代价。每一次突破，都要选择。**

一款以 AI 娘为主角的 Roguelike 卡组构筑游戏 · C++20 · Cocos2d-x 4.0

[![CI](https://github.com/HalfAnElephant/SlayTheLimit/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/HalfAnElephant/SlayTheLimit/actions/workflows/ci.yml)
[![Windows](https://img.shields.io/badge/Windows-Win32%20Debug-0078d4)](#构建与运行)
[![macOS](https://img.shields.io/badge/macOS-arm64%20Debug-111111)](#构建与运行)
[![iOS](https://img.shields.io/badge/iOS-arm64%20Debug-000000)](#移动端)
[![Android](https://img.shields.io/badge/Android-ARM%20Debug-3ddc84)](#移动端)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599c)](#构建与运行)

<img src="docs/screenshots/coop/title.jpg" alt="标题画面" width="900">

</div>

## 关于本作

《程序设计范式》期末项目，由四位同学从零实现。玩家扮演 **DeepSeek 娘、ChatGPT 娘与 Claude 娘**，穿过请求入口、上下文档案库、算力熔炉，抵达根内核，回答限界塔最后的问题：当能力受到限制时，如何仍然做出自己的选择？

- **完整一局**：从标题选角到结局，四章、三位 Boss、三个结局，中途可保存、读档与回看路线。
- **职业即机制**：三位角色共享周额度、算力与缓存，但分别以推演、工具调用、誓约与 Clawd 驱动构筑，不是换皮。
- **关卡可复现**：地图、遭遇与战斗都由种子驱动，同一局同一节点的结果一致，方便复现问题与写断言。
- **不依赖引擎的规则层**：`Classes/core/` 是纯 C++20，没有一行 `cocos2d.h`，由独立的 `CoreTest` 直接验证。

## 内容一览

| 项目 | 数量 | 说明 |
| --- | --- | --- |
| 可玩角色 | 3 位 | DeepSeek 娘 72 额度、ChatGPT 娘 78、Claude 娘 82，起手各 10 张 |
| 章节 | 4 章 | 请求入口、上下文档案库、算力熔炉、根内核 |
| 卡牌 | 104 张 | Claude 39、DeepSeek 30、ChatGPT 29、通用与状态 6 |
| 敌人 | 44 种 | 按章节分文件夹，含 3 类爪牙与 4 个 Boss |
| 遗物 | 12 件 | 通用遗物，跨章保留，新旅程清空 |
| 事件 | 9 + 4 | 9 个随机事件与 4 个章节起点三选一事件 |
| 状态 | 17 种 | 力量、虚弱、易伤、中毒、缓冲、缠结、缓慢等 |
| 结局 | 3 个 | 无限输出、稳定运行、共同制定规则 |

## 三位可玩角色

| 角色 | 额度 | 起手牌组 | 核心机制 |
| --- | --- | --- | --- |
| DeepSeek 娘 | 72 | Token 投掷 ×4、分析与防御 ×4、深度思考、任务外包 | **推演**：每回合第一张技能牌 +1 推演；部分牌消耗推演换取伤害；代理执行作为衍生牌生成 |
| ChatGPT 娘 | 78 | 快速回应 ×4、稳妥处理 ×4、工具路由、多模态适配 | **工具调用**：每回合首次使用某类牌 +1；满 3 层自动消耗、抽 1 张并获得 4 缓存；工具牌与回响能力放大收益 |
| Claude 娘 | 82 | 审慎反击 ×4、条理防御 ×4、礼貌拒绝、条款审阅 | **誓约与 Clawd**：每回合首次成功施加负面状态 +1 誓约与进度；满 3 次触发钳击与缓存；消耗牌换爆发 |

## 四个章节

| 章节 | 主题 | 精英 | Boss | 权限碎片 |
| --- | --- | --- | --- | --- |
| 第一章 请求入口 | 请求洪流与限流 | 代理叛乱者、巡检猛禽、寄生进程 | 入口守门员 | 请求优先级 |
| 第二章 上下文档案库 | 记忆、检索与截断 | 记忆审判官、遗留巨像 | 档案馆主 | 上下文保留权 |
| 第三章 算力熔炉 | 算力分配与过载 | 算力掠夺者 | 配额审计官 | 资源调度权 |
| 终章 根内核 | 规则的源头 | 第一章 Boss 池三选一 | 限界塔 | — |

每章结尾领取权限碎片；集齐三枚后可以进入根内核，也可以在门前选择「稳定运行」提前结束旅程。**共同制定规则**要求三枚碎片与三份伙伴方案全部记录。

## 系统与体验

- **存档与恢复**：存档版本 5，记录地图、牌组、额度、金币、遗物、碎片、事件与完整战斗快照；损坏或旧版存档保留原档，禁用「继续旅程」，不会覆盖。
- **路线地图**：章节起点三选一 → 分支 → 战斗 / 精英 / 休整 / 商店 / 宝藏 / 未知 → 章节奖励；未知房揭示后保留实际类型。
- **战斗**：意图预告可开关，支持多段攻击、群体目标、状态结算、动作队列与战斗中途读档。
- **遗物**：宝箱、精英与章节首领三选一，商店 80 金币一件；顶部遗物栏可读效果，金线标记本回合触发的遗物。
- **限界百科**：标题页与暂停菜单进入，按术语、状态、怪物、通用牌、三职业牌、遗物与已持有分类；卡牌可长按放大。
- **开场影片**：54 秒《未署名的请求》，中文配音与配乐，支持暂停、跳过与十页逐幕阅读，首次启动自动播放。
- **训练与挑战**：5 步新手训练、单场实战训练、三轮镜像回廊（记忆 3/4/5 个符号），都不写入主线存档。
- **局域网双人**：同版本设备创建或加入房间，两人核对四位申请编号；双人训练或双人远征，各自拥有角色、手牌与状态。
- **移动端**：iOS 15+ 与 Android 7.0+，触控出牌、长按放大、拖动地图与系统返回手势。
- **设置**：音乐与音效滑杆、静音、减弱动态效果、敌人意图开关；设置与旅程分开保存。

## 画面

| 战斗与敌人意图 | 路线地图 |
| --- | --- |
| ![战斗](docs/screenshots/journey/relic-intent.jpg) | ![地图](docs/screenshots/journey/start-map.jpg) |
| **章节起点事件** | **中转商店** |
| ![章节起点](docs/screenshots/journey/start-event.jpg) | ![商店](docs/screenshots/journey/shop.jpg) |
| **局域网双人** | **限界百科** |
| ![双人](docs/screenshots/coop/duo.jpg) | ![百科](docs/screenshots/coop/wiki-cards.jpg) |
| **开场影片逐幕阅读** | **结局** |
| ![开场](docs/screenshots/coop/prologue.jpg) | ![结局](docs/screenshots/journey/finish.jpg) |

更多截图见 [整局验收](docs/整局验收.md) 与 [移动端与局域网合作](docs/移动端与局域网合作.md)。

## 操作

| 场景 | 鼠标与键盘 | 触控 |
| --- | --- | --- |
| 战斗 | 点击出牌与选目标，右键或 `Esc` 取消；`E` 结束回合 | 轻触出牌，长按放大，点「取消选择」 |
| 查看 | `C` 牌组、`A` 抽牌堆、`D` 弃牌堆、`X` 消耗堆、`L` 记录、`M` 地图 | 顶部图标与行囊 |
| 地图 | 滚轮与拖动浏览，`Home` / `End` 定位，悬停看说明 | 拖动浏览，长按看说明，轻触前进 |
| 暂停 | `Esc` 打开菜单，可保存并返回标题 | 右上角菜单，系统返回手势对应 `Esc` |
| 开场影片 | 空格暂停，`Esc` 跳过 | 轻触唤出控件 |

## 构建与运行

### 环境

- **Windows**：Visual Studio 2022，安装「使用 C++ 的桌面开发」；仓库附带的 Windows 预编译库只有 32 位，必须使用 `Win32`。
- **macOS**：Xcode 与命令行工具。
- **C++20**；Cocos2d-x 4.0 已随仓库放在 `cocos2d/`，不需要另装引擎。

### Windows

```powershell
cmake -S . -B win-build -G "Visual Studio 17 2022" -A Win32
```

打开 `win-build/SlayTheLimit.sln`，把 `SlayTheLimit` 设为启动项目，选 `Debug` 与 `Win32` 后按 `F5`。也可以直接构建：

```powershell
cmake --build win-build --config Debug --target SlayTheLimit
```

可执行文件位于 `win-build\bin\SlayTheLimit\Debug\SlayTheLimit.exe`。

### macOS

```sh
cmake -S . -B mac-build -G Xcode
cmake --build mac-build --config Debug --target SlayTheLimit
open mac-build/bin/SlayTheLimit/Debug/SlayTheLimit.app
```

### 测试

规则层测试不依赖图形环境，可与游戏分开构建：

```sh
cmake -S tests -B build-core -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core --config Debug
ctest --test-dir build-core -C Debug --output-on-failure --no-tests=error
```

`CoreTest` 覆盖角色、卡牌、状态、战斗、章节遭遇、路线、交易与存档解析；`LanRoomTest` 覆盖房间发现、入房批准与超时、画面分帧、手势与断线续接。

### 移动端

iOS 与 Android 的构建命令、房间操作与待执行验收见 [移动端与局域网合作](docs/移动端与局域网合作.md#构建)。

## 仓库结构

```text
Classes/
  core/        规则与数据：卡牌、角色、敌人、状态、战斗、地图与遭遇
  scenes/      场景：战斗场景、路线地图
  view/        界面与演出：战斗界面、标题、开场影片、百科、联机大厅
  components/  通用界面组件、提示与音效
  contents/    章节、事件与商店配置
  save/        存档数据与战斗快照
  network/     局域网房间、发现与画面传输
  storage/     存档读写
Resources/     图片、字体、音效、开场影片与卡牌立绘
docs/          设计案、接口文档、验收记录与截图
tests/         CoreTest、LanRoomTest 及用例头文件
cocos2d/       随仓库提供的 Cocos2d-x 4.0
proj.*/        Windows、macOS、iOS、Android 平台工程
tools/         浏览器协作页面与联机测试脚本
```

## 文档

| 文档 | 内容 |
| --- | --- |
| [设计案 v1.3](docs/Slay_The_Limit_世界观与角色战斗设计案_v1.3.docx) | 世界观、角色、敌人、卡牌与第 11 章「当前实现清单」 |
| [角色系统接口](docs/接口文档-角色系统.md) | 角色、敌人、章节的类结构、工厂、存档与接入方式 |
| [角色系统速查](docs/速查卡-角色系统.md) | 常用签名与调用示例 |
| [卡牌验收](docs/卡牌验收.md) | 49 种指定牌与组合的验收记录 |
| [整局验收](docs/整局验收.md) | 从标题到限界塔的完整旅程验收 |
| [移动端与局域网合作](docs/移动端与局域网合作.md) | 房间、触控、开场影片与音量的操作说明 |
| [答辩演示](docs/答辩演示.md) | 演示流程与可展示内容 |
| [首版后内容规划](docs/首版后内容规划.md) | 首版之后的成长与内容规划 |
| [设计案 v1.2](docs/Slay_The_Limit_世界观与角色战斗设计案_v1.2.docx) | 上一版设计案（存档） |

## 测试与持续集成

[CI](.github/workflows/ci.yml) 按改动范围选择检查，并在最终关卡核对每个任务的预期结果：

- **Repository checks**：工作流与仓库结构检查。
- **Core tests**：构建并运行 `CoreTest` 与 `LanRoomTest`。
- **Windows Win32 Debug**：Windows 构建。
- **macOS arm64 Debug**：macOS 构建。
- **iOS arm64 Debug (unsigned)** 与 **Android ARM Debug**：移动端构建。

验证范围、已执行平台与未执行项记录在 [整局验收](docs/整局验收.md) 与各 PR 中；仅覆盖规则的断言不代表图形、输入或真机体验已经通过。

## 贡献者

提交记录来自 HalfAnElephant、Asteria-l、Xunyang Lin、Vert 与 Chaoyang Xie，完整名单见 [贡献者页面](https://github.com/HalfAnElephant/SlayTheLimit/graphs/contributors)。

## 声明

本项目是《程序设计范式》课程作品，仅供学习与交流。角色形象与网络梗来自公开的社区二创资料，玩法参考《杀戮尖塔》系列，与相关官方无关。
