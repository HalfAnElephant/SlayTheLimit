# Repository Guidelines

## Project Structure

SlayTheLimit is a C++20 game built with Cocos2d-x. `Classes/` contains shared game code. `Classes/core/` holds gameplay rules and role implementations, while `Classes/view/` and `BattleScene.cpp` handle presentation. Keep gameplay rules independent of Cocos2d-x headers. Put platform entry points in the matching `proj.*` directory and leave the bundled engine in `cocos2d/` unless an engine change is required.

Put assets in `Resources/` and refer to them by case-sensitive relative paths such as `hud/heart.png`. Register new `.cpp` and `.h` files in `GAME_SOURCE` and `GAME_HEADER` in the root `CMakeLists.txt`. See `docs/` for role-system references.

## Build and Run

**Windows (team default).** Install Visual Studio 2022 with Desktop development with C++. Generate the solution from the repository root:

```powershell
cmake -S . -B win-build -G "Visual Studio 17 2022" -A Win32
```

Open `win-build/SlayTheLimit.sln`, set `SlayTheLimit` as the startup project, and press F5 with `Debug` and `Win32` selected. The bundled Windows libraries require Win32.

**macOS.** With Xcode installed, configure, build, and launch the Debug app from the repository root:

```sh
cmake -S . -B mac-build -G Xcode
cmake --build mac-build --config Debug --target SlayTheLimit
open mac-build/bin/SlayTheLimit/Debug/SlayTheLimit.app
```

## Coding Style

Follow the [repository naming conventions](CONTRIBUTING.md#命名规范) for all project-owned code. Use four spaces for indentation. Save `.h` and `.cpp` files as UTF-8 with BOM and `CMakeLists.txt` as UTF-8 without BOM.

## Testing

[CoreTest](tests/CoreTest.cpp) is a standalone C++20 test executable registered with [CTest](tests/CMakeLists.txt). It checks roles, cards, status effects, combat, chapter encounters, routes, transactions and save parsing. When local core verification is needed, run these commands from the repository root.

```sh
cmake -S tests -B build-core -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core --config Debug
ctest --test-dir build-core -C Debug --output-on-failure --no-tests=error
```

The [CI workflow](.github/workflows/ci.yml) selects checks by changed paths. Record the jobs that actually ran. For gameplay changes, also launch the game and exercise the affected controls, assets, HUD, animation timing and save recovery. Record the platform, steps and results in the PR. If you develop on macOS, ask a teammate to check Windows Win32 gameplay. See the [journey checklist](docs/整局验收.md) and [card cases](docs/卡牌验收.md). For docs-only changes, check Markdown rendering and links.

## Commits and Pull Requests

Open or claim an issue before starting. Branch from `main` (for example, `feat/12-battle-scene`) and use action-oriented commit subjects such as `feat: 添加战斗场景`. Open a PR against `main`, explain the change and verification, and link the issue with `Closes #12` or `Refs #12` for partial work. Attach a screenshot or short video for UI changes and request a teammate review before merging.
