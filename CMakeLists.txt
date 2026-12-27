#/****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2015-2017 Chukong Technologies Inc.
#
# http://www.cocos2d-x.org
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.6)

set(APP_NAME SlayTheLimit)

# Xcode 默认使用 SDK 版本作为系统下限，开发机系统低于 SDK 时 Finder 会拒绝启动。
# 桌面端保留显式指定的部署目标，本项目默认使用 Xcode 27 支持的 macOS 12 起点。
if(CMAKE_HOST_APPLE AND (NOT CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    AND NOT CMAKE_OSX_DEPLOYMENT_TARGET AND NOT DEFINED ENV{MACOSX_DEPLOYMENT_TARGET}
    AND NOT CMAKE_OSX_SYSROOT MATCHES "iphone|appletv|watch")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0")
endif()

project(${APP_NAME})

if(NOT DEFINED BUILD_ENGINE_DONE)  # 引擎只构建一次，已构建过就跳过
    set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cocos2d)
    set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

    include(CocosBuildSet)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)
endif()

# 游戏源码与头文件列表，新增 .cpp/.h 时在这里登记
set(GAME_SOURCE)
set(GAME_HEADER)

set(GAME_RES_FOLDER
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
    )
if(APPLE OR WINDOWS)
    cocos_mark_multi_resources(COMMON_RESOURCE_FILES RES_TO "Resources" FOLDERS ${GAME_RES_FOLDER})
endif()

# 按平台追加各端特有的源码与头文件
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/scenes/BattleScene.cpp
     Classes/scenes/RouteMapScene.cpp
     Classes/core/roles/enemies/Enemy.cpp
     Classes/core/roles/enemies/MonsterId.cpp
     Classes/core/roles/enemies/prompt_gateway/BitNibblerRole.cpp
     Classes/core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.cpp
     Classes/core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ComputeConstructRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ContextCrawlerRole.cpp
     Classes/core/roles/enemies/prompt_gateway/BugSporeRole.cpp
     Classes/core/roles/enemies/prompt_gateway/FeralParserRole.cpp
     Classes/core/roles/enemies/prompt_gateway/GatekeeperRole.cpp
     Classes/core/roles/enemies/prompt_gateway/HallucinationEyeRole.cpp
     Classes/core/roles/enemies/prompt_gateway/HallucinationFogcapRole.cpp
     Classes/core/roles/enemies/prompt_gateway/InkPhantomRole.cpp
     Classes/core/roles/enemies/prompt_gateway/KinFollowerRole.cpp
     Classes/core/roles/enemies/prompt_gateway/KinPriestRole.cpp
     Classes/core/roles/enemies/prompt_gateway/LegacyColossusRole.cpp
     Classes/core/roles/enemies/prompt_gateway/LogSlimeMediumRole.cpp
     Classes/core/roles/enemies/prompt_gateway/LogSlimeSmallRole.cpp
     Classes/core/roles/enemies/prompt_gateway/MiniAgentRole.cpp
     Classes/core/roles/enemies/prompt_gateway/PatrolRaptorRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ParasiteProcessRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ProtocolBeastRole.cpp
     Classes/core/roles/enemies/prompt_gateway/QuantizationBeetleRole.cpp
     Classes/core/roles/enemies/prompt_gateway/RequestNoiseSwarmRole.cpp
     Classes/core/roles/enemies/prompt_gateway/RogueAgentRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ScraperAssassinRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ScraperAxeRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ScraperBruteRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ScraperCrossbowRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ScraperTrackerRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.cpp
     Classes/core/roles/enemies/prompt_gateway/ThrottleVineRole.cpp
     Classes/core/roles/enemies/prompt_gateway/TokenLeechRole.cpp
     Classes/core/roles/enemies/prompt_gateway/WrigglerProcessRole.cpp
     Classes/core/roles/enemies/context_archive/ContextDevourerRole.cpp
     Classes/core/roles/enemies/context_archive/CuratorRole.cpp
     Classes/core/roles/enemies/context_archive/HallucinationEchoRole.cpp
     Classes/core/roles/enemies/context_archive/MemoryJudgeRole.cpp
     Classes/core/roles/enemies/context_archive/SafetyReviewerRole.cpp
     Classes/core/roles/enemies/compute_furnace/ComputePlundererRole.cpp
     Classes/core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.cpp
     Classes/core/roles/enemies/compute_furnace/IsolatedAgentRole.cpp
     Classes/core/roles/enemies/compute_furnace/OverloadCoreRole.cpp
     Classes/core/roles/enemies/compute_furnace/QuotaAuditorRole.cpp
     Classes/core/roles/enemies/root_kernel/TheLimitRole.cpp
     Classes/core/battle/Battle.cpp
     Classes/core/battle/BattleSnapshot.cpp
     Classes/core/battle/BattleEffects.cpp
     Classes/core/cards/GPTCards.cpp
     Classes/core/battle/BattleField.cpp
     Classes/core/buffs/Buff.cpp
     Classes/core/route/RouteMap.cpp
     Classes/core/route/Encounter.cpp
     Classes/core/route/EncounterDirector.cpp
     Classes/core/cards/Card.cpp
     Classes/core/cards/ClaudeCards.cpp
     Classes/core/cards/DeepSeekCards.cpp
     Classes/core/roles/BaseRole.cpp
     Classes/core/roles/playerroles/BasePlayerRole.cpp
     Classes/core/roles/playerroles/DeepSeekRole.cpp
     Classes/core/roles/playerroles/GPTRole.cpp
     Classes/core/roles/playerroles/ClaudeRole.cpp
     Classes/components/AnimatedRoleSprite.cpp
     Classes/network/Discovery.cpp
     Classes/network/FrameCodec.cpp
     Classes/network/LanRoom.cpp
     Classes/view/Coop.cpp
     Classes/view/LanLobby.cpp
     Classes/view/SharedGame.cpp
     Classes/view/Sound.cpp
     Classes/view/Opening.cpp
     Classes/view/MirrorChallenge.cpp
     Classes/view/SceneSwitch.cpp
     Classes/view/DuoScene.cpp
     Classes/view/Wiki.cpp
     Classes/save/SaveData.cpp
     Classes/storage/SaveStore.cpp
     )
list(APPEND GAME_HEADER
     Classes/AppDelegate.h
     Classes/scenes/BattleScene.h
     Classes/scenes/RouteMapScene.h
     Classes/core/roles/enemies/Enemy.h
     Classes/core/roles/enemies/MonsterId.h
     Classes/core/roles/enemies/prompt_gateway/BitNibblerRole.h
     Classes/core/roles/enemies/prompt_gateway/CacheSlimeMediumRole.h
     Classes/core/roles/enemies/prompt_gateway/CacheSlimeSmallRole.h
     Classes/core/roles/enemies/prompt_gateway/ComputeConstructRole.h
     Classes/core/roles/enemies/prompt_gateway/ComputeJaxfruitRole.h
     Classes/core/roles/enemies/prompt_gateway/ContextCrawlerRole.h
     Classes/core/roles/enemies/prompt_gateway/BugSporeRole.h
     Classes/core/roles/enemies/prompt_gateway/FeralParserRole.h
     Classes/core/roles/enemies/prompt_gateway/GatekeeperRole.h
     Classes/core/roles/enemies/prompt_gateway/HallucinationEyeRole.h
     Classes/core/roles/enemies/prompt_gateway/HallucinationFogcapRole.h
     Classes/core/roles/enemies/prompt_gateway/InkPhantomRole.h
     Classes/core/roles/enemies/prompt_gateway/KinFollowerRole.h
     Classes/core/roles/enemies/prompt_gateway/KinPriestRole.h
     Classes/core/roles/enemies/prompt_gateway/LegacyColossusRole.h
     Classes/core/roles/enemies/prompt_gateway/LogSlimeMediumRole.h
     Classes/core/roles/enemies/prompt_gateway/LogSlimeSmallRole.h
     Classes/core/roles/enemies/prompt_gateway/MiniAgentRole.h
     Classes/core/roles/enemies/prompt_gateway/PatrolRaptorRole.h
     Classes/core/roles/enemies/prompt_gateway/ParasiteProcessRole.h
     Classes/core/roles/enemies/prompt_gateway/ProtocolBeastRole.h
     Classes/core/roles/enemies/prompt_gateway/QuantizationBeetleRole.h
     Classes/core/roles/enemies/prompt_gateway/RequestNoiseSwarmRole.h
     Classes/core/roles/enemies/prompt_gateway/RogueAgentRole.h
     Classes/core/roles/enemies/prompt_gateway/ScraperAssassinRole.h
     Classes/core/roles/enemies/prompt_gateway/ScraperAxeRole.h
     Classes/core/roles/enemies/prompt_gateway/ScraperBruteRole.h
     Classes/core/roles/enemies/prompt_gateway/ScraperCrossbowRole.h
     Classes/core/roles/enemies/prompt_gateway/ScraperTrackerRole.h
     Classes/core/roles/enemies/prompt_gateway/ThrottleEnforcerRole.h
     Classes/core/roles/enemies/prompt_gateway/ThrottleVineRole.h
     Classes/core/roles/enemies/prompt_gateway/TokenLeechRole.h
     Classes/core/roles/enemies/prompt_gateway/WrigglerProcessRole.h
     Classes/core/roles/enemies/context_archive/ContextDevourerRole.h
     Classes/core/roles/enemies/context_archive/CuratorRole.h
     Classes/core/roles/enemies/context_archive/HallucinationEchoRole.h
     Classes/core/roles/enemies/context_archive/MemoryJudgeRole.h
     Classes/core/roles/enemies/context_archive/SafetyReviewerRole.h
     Classes/core/roles/enemies/compute_furnace/ComputePlundererRole.h
     Classes/core/roles/enemies/compute_furnace/ConcurrentSchedulerRole.h
     Classes/core/roles/enemies/compute_furnace/IsolatedAgentRole.h
     Classes/core/roles/enemies/compute_furnace/OverloadCoreRole.h
     Classes/core/roles/enemies/compute_furnace/QuotaAuditorRole.h
     Classes/core/roles/enemies/root_kernel/TheLimitRole.h
     Classes/core/battle/Battle.h
     Classes/core/battle/BattleField.h
     Classes/core/buffs/Buff.h
     Classes/core/route/RouteMap.h
     Classes/core/route/Encounter.h
     Classes/core/route/EncounterDirector.h
     Classes/core/cards/Card.h
     Classes/core/roles/BaseRole.h
     Classes/core/roles/playerroles/BasePlayerRole.h
     Classes/core/roles/playerroles/DeepSeekRole.h
     Classes/core/roles/playerroles/GPTRole.h
     Classes/core/roles/playerroles/ClaudeRole.h
     Classes/components/AnimatedRoleSprite.h
     Classes/view/BattleView.h
     Classes/network/Discovery.h
     Classes/network/FrameCodec.h
     Classes/network/LanRoom.h
     Classes/view/Coop.h
     Classes/view/SharedGame.h
     Classes/view/Sound.h
     Classes/view/Opening.h
     Classes/view/MirrorChallenge.h
     Classes/view/SceneSwitch.h
     Classes/components/BaseTopbar.h
     Classes/components/HoverListener.h
     Classes/components/BattleHand.h
     Classes/components/BattleHud.h
     Classes/components/BattleTopbar.h
     Classes/components/EndTurnButton.h
     Classes/components/RouteTopbar.h
     Classes/components/CardButton.h
     Classes/components/HpBar.h
     Classes/components/ToolKits.h
     Classes/components/ConfirmDialog.h
     Classes/core/Relic.h
     Classes/view/Wiki.h
     Classes/save/SaveData.h
     Classes/storage/SaveStore.h
     Classes/contents/RouteMapContent.h
     )

if(ANDROID)
    # Android 下 APP_NAME 要与 AndroidManifest.xml 中的名称一致
    set(APP_NAME MyGame)
    list(APPEND GAME_SOURCE
         proj.android/app/jni/hellocpp/main.cpp
         proj.android/app/jni/hellocpp/RoomDiscovery.cpp
         )
elseif(LINUX)
    list(APPEND GAME_SOURCE
         proj.linux/main.cpp
         )
elseif(WINDOWS)
    list(APPEND GAME_HEADER
         proj.win32/main.h
         proj.win32/resource.h
         )
    list(APPEND GAME_SOURCE
         proj.win32/main.cpp
         proj.win32/RoomDiscovery.cpp
         proj.win32/game.rc
         ${COMMON_RESOURCE_FILES}
         )
elseif(APPLE)
    list(APPEND GAME_SOURCE proj.ios_mac/RoomDiscovery.mm)
    set_source_files_properties(proj.ios_mac/RoomDiscovery.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
    if(IOS)
        list(APPEND GAME_HEADER
             proj.ios_mac/ios/AppController.h
             proj.ios_mac/ios/RootViewController.h
             )
        set(APP_UI_RES
            proj.ios_mac/ios/LaunchScreen.storyboard
            proj.ios_mac/ios/Images.xcassets
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/ios/main.m
             proj.ios_mac/ios/AppController.mm
             proj.ios_mac/ios/RootViewController.mm
             proj.ios_mac/ios/Prefix.pch
             ${APP_UI_RES}
             )
    elseif(MACOSX)
        set(APP_UI_RES
            proj.ios_mac/mac/Icon.icns
            proj.ios_mac/mac/Info.plist
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/mac/main.cpp
             proj.ios_mac/mac/Prefix.pch
             ${APP_UI_RES}
             )
    endif()
    list(APPEND GAME_SOURCE ${COMMON_RESOURCE_FILES})
endif()

# 汇总所有代码文件，供 add_executable / add_library 使用
set(ALL_CODE_FILES
    ${GAME_HEADER}
    ${GAME_SOURCE}
    )
if(NOT ANDROID)
    add_executable(${APP_NAME} ${ALL_CODE_FILES})
else()
    add_library(${APP_NAME} SHARED ${ALL_CODE_FILES})
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos/platform/android ${ENGINE_BINARY_PATH}/cocos/platform)
    target_link_libraries(${APP_NAME} -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive)
endif()

set_target_properties(${APP_NAME} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_link_libraries(${APP_NAME} cocos2d)
if(WINDOWS)
    target_link_libraries(${APP_NAME} ws2_32 dnsapi)
endif()
target_include_directories(${APP_NAME}
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include/
)

if(MSVC)
    # 让 MSVC 按 UTF-8 解析源码，中文注释和 u8"..." 字面量才不会乱码。
    target_compile_options(${APP_NAME} PRIVATE /utf-8)
endif()

# 生成引擎所需的工程配置
setup_cocos_app_config(${APP_NAME})
if(APPLE)
    set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
    set_xcode_property(${APP_NAME} INSTALL_PATH "\$(LOCAL_APPS_DIR)")

    if(MACOSX)
        set_xcode_property(${APP_NAME} INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist")
    elseif(IOS)
        set_xcode_property(${APP_NAME} INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/ios/Info.plist")
        set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
        set_xcode_property(${APP_NAME} PRODUCT_BUNDLE_IDENTIFIER "org.cocos2dx.SlayTheLimit")
        set_xcode_property(${APP_NAME} TARGETED_DEVICE_FAMILY "1,2")
        set_xcode_property(${APP_NAME} CLANG_ENABLE_OBJC_ARC "YES")
    endif()

    # 需要真机签名时填写 DEVELOPMENT_TEAM
    #set_xcode_property(${APP_NAME} DEVELOPMENT_TEAM "GRLXXXX2K9")
elseif(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
endif()

if(LINUX OR WINDOWS)
    cocos_get_resource_path(APP_RES_DIR ${APP_NAME})
    cocos_copy_target_res(${APP_NAME} LINK_TO ${APP_RES_DIR} FOLDERS ${GAME_RES_FOLDER})
endif()
