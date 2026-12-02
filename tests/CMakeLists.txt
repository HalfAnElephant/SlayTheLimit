cmake_minimum_required(VERSION 3.20)
project(SlayTheLimitCoreTests LANGUAGES CXX)
enable_testing()

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../Classes/core/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Classes/core/roles/*.cpp"
)
add_executable(CoreTest CoreTest.cpp ${CORE_SOURCES}
    ../Classes/core/battle/Battle.cpp
    ../Classes/core/cards/Card.cpp
)
target_compile_features(CoreTest PRIVATE cxx_std_20)
target_include_directories(CoreTest PRIVATE ../Classes)
add_test(NAME CoreTest COMMAND CoreTest)
