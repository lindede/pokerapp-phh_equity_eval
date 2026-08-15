cmake_minimum_required(VERSION 3.20)
project(pokerapp-phh_equity_eval VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MinGW Makefiles 为单配置生成器：未指定时默认 Release，避免无优化编译
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type (Debug, Release, RelWithDebInfo)" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT CMAKE_CROSSCOMPILING)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-march=native)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-O0 -g)
    endif()
endif()

add_subdirectory(src/lib/pokerstove)

add_library(equity_core
    src/card/deck.cpp
    src/range/range_parser.cpp
    src/eval/hand_evaluator.cpp
    src/eval/hand_type.cpp
    src/eval/equity_calc.cpp
    src/eval/equity_calc_mc.cpp
    src/eval/equity_calc_hd_hhd.cpp
    src/eval/hand_distribution.cpp
    src/cli/parser.cpp
    src/cli/output.cpp
    src/cli/hand_names.cpp
    src/util/console_encoding.cpp
)

target_include_directories(equity_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(equity_core PUBLIC pokerstove::penum)

add_executable(pokerapp-phh_equity_eval src/main.cpp)
target_link_libraries(pokerapp-phh_equity_eval PRIVATE equity_core)

option(BUILD_TESTS "Build unit tests" OFF)

if(BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(equity_tests
        tests/test_card.cpp
        tests/test_hand_evaluator.cpp
        tests/test_hand_type.cpp
        tests/test_range_parser.cpp
        tests/test_equity_calc.cpp
    )
    target_link_libraries(equity_tests PRIVATE equity_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(equity_tests)
endif()
