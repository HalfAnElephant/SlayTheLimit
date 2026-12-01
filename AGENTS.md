# Repository Guidelines

## Project Structure

SlayTheLimit is a C++20 game built with Cocos2d-x. `Classes/` contains shared game code. `Classes/core/` holds gameplay rules and role implementations, while `Classes/view/` and `HelloWorldScene.cpp` handle presentation. Keep gameplay rules independent of Cocos2d-x headers. Put platform entry points in the matching `proj.*` directory and leave the bundled engine in `cocos2d/` unless an engine change is required.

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

Use four spaces for indentation and match nearby C++ naming. Core classes and public methods use PascalCase (`PlayerRole`, `SpendEnergy`), and private fields use trailing underscores (`max_energy_`). Save `.h` and `.cpp` files as UTF-8 with BOM and `CMakeLists.txt` as UTF-8 without BOM.

## Testing

The game has no dedicated automated test suite or coverage target. For gameplay changes, build and launch the app, then exercise the affected behavior. For a battle scene change, check that assets load and the affected controls or HUD updates work. Record the platform, steps, and results. If you develop on macOS, ask a teammate to verify gameplay changes on Windows. For docs-only changes, check Markdown rendering and links.

## Commits and Pull Requests

Open or claim an issue before starting. Branch from `main` (for example, `feat/12-battle-scene`) and use action-oriented commit subjects such as `feat: 添加战斗场景`. Open a PR against `main`, explain the change and verification, and link the issue with `Closes #12` or `Refs #12` for partial work. Attach a screenshot or short video for UI changes and request a teammate review before merging.
