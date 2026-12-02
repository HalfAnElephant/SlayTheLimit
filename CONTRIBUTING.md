# SlayTheLimit 协作规范

团队默认在 **Windows 上使用 Visual Studio 2022** 开发和验证。macOS 可以用同一份源码继续开发。

## Windows 开发

1. 在 Visual Studio Installer 中安装「使用 C++ 的桌面开发」工作负载，确认终端可用 `cmake`。
2. 克隆仓库，在项目根目录执行：

   ```powershell
   cmake -S . -B win-build -G "Visual Studio 17 2022" -A Win32
   ```

3. 打开生成的 `win-build/SlayTheLimit.sln`，右键 `SlayTheLimit` 并设为启动项目，选 `Debug` 和 `Win32` 后按 `F5`。使用 `Win32` 是因为仓库附带的 Windows 预编译依赖包含 32 位库。

## 代码与资源

- 游戏逻辑和场景的 `.h`、`.cpp` 放在 `Classes/`。新增文件时，在根目录 `CMakeLists.txt` 的 `GAME_HEADER`、`GAME_SOURCE` 中登记。
- 图片、字体和音效放在 `Resources/`。用相对路径加载，路径大小写与文件名一致。
- 共用代码使用标准 C++ 和 Cocos2d-x API。平台专属代码放在对应的 `proj.*` 目录。引擎和预编译依赖随仓库提供，调整时在 PR 中说明原因和影响的平台。

### 命名规范

项目自有代码采用《阿里巴巴 Java 开发手册（泰山版）》的命名风格。以下是仓库中 C++、平台代码和构建脚本的对应写法。 [手册的命名风格](https://www.cnblogs.com/xinhaifeihai/p/15966641.html)

| 对象 | 约定和示例 |
|---|---|
| 类和结构体 | 用大驼峰，如 `BattleScene`。抽象类以 `Base` 开头，如 `BaseRole`。异常类以 `Exception` 结尾，测试类以被测类名开头并以 `Test` 结尾。以一个类为主的 C++ 文件用该类的名字。 |
| 方法、函数、字段、参数和局部变量 | 用小驼峰，如 `spendEnergy`、`maxEnergy`、`handIndex`。简单取值方法用 `get` 前缀，如 `getHealth`。布尔查询方法可用 `is`、`can`，数据对象的布尔字段用 `enabled` 这类状态名。 |
| 枚举类型 | 用大驼峰并加 `Enum` 后缀，如 `RoleIdEnum`。枚举成员用全大写下划线，如 `NOISE_SWARM`。 |
| 常量、头文件保护宏和共享 CMake 变量 | 用全大写下划线，如 `CARDS_PER_TURN`、`SLAY_THE_LIMIT_BATTLE_SCENE_H`、`GAME_SOURCE`。 |
| 包名和命名空间 | 新增部分用小写单数英文单词。 |

自有标识符首尾避免下划线和美元符号。名称用清楚的完整单词，保留 `ID`、`GPT` 等通用或专有缩写。Cocos2d-x 和操作系统规定的回调、入口和宏沿用接口原名。已登记的应用和组件标识、资源路径、动画键按现有格式引用。

## Issue、分支与 PR

1. 计划新功能或修复时，先建 Issue 记录目标和验收条件，或填写能复现问题的步骤。开工前在 Issue 里说明由谁负责。
2. 从最新的 `main` 建分支，例如 `feat/12-battle-scene` 或 `fix/15-card-layout`。提交标题写清动作和对象，例如 `feat: 添加战斗场景`。
3. 向 `main` 提 PR，填写改动、关联 Issue 和验证结果。完成整个 Issue 时用 `Closes #12`，只完成一部分时用 `Refs #12`。界面改动附截图或短视频。
4. 请一位队友审查后合并。涉及游戏代码的 PR 以 Windows 构建和运行作为默认验证。若开发者用 macOS，可在 PR 中记录 macOS 的结果，再请 Windows 队友验证受影响的功能。

按改动范围执行验证。PR 中写清实际使用的平台、步骤和结果。纯文档改动检查渲染与链接即可。

## macOS 开发

已安装 Cocos Console 时，在项目根目录运行 `cocos run -p mac`，只检查编译可用 `cocos compile -p mac`。可以在 VS Code 终端执行，编译使用 Xcode 工具链。

也可以在项目根目录直接用 CMake：

```sh
cmake -S . -B mac-build -G Xcode
cmake --build mac-build --config Debug --target SlayTheLimit
open mac-build/bin/SlayTheLimit/Debug/SlayTheLimit.app
```

切换分支或拉取改动后，如果 `CMakeLists.txt` 的源文件列表有变化，先执行第一条命令重新生成 Xcode 工程，再构建或在 Xcode 中运行。旧工程会漏编新增的源文件，导致链接时报 `Undefined symbols`。
