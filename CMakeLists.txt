cmake_minimum_required(VERSION 3.20)
project(oop_lab_5 LANGUAGES CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and LeakSanitizer" ON)

add_library(lab_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(lab_options INTERFACE -Wall -Wextra -Wpedantic)
    if(ENABLE_SANITIZERS)
        target_compile_options(lab_options INTERFACE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(lab_options INTERFACE -fsanitize=address)
    endif()
endif()

add_library(flight_tree src/flight_tree.cpp)
target_include_directories(flight_tree PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(flight_tree PUBLIC lab_options)

add_executable(oop_lab_5 src/main.cpp)
target_link_libraries(oop_lab_5 PRIVATE flight_tree)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.14.0
            TIMEOUT 60
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(oop_lab_5_tests tests/flight_tree_test.cpp)
    target_link_libraries(oop_lab_5_tests PRIVATE flight_tree GTest::gtest_main)
    add_test(NAME oop_lab_5_tests COMMAND oop_lab_5_tests)
    set_tests_properties(oop_lab_5_tests PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1")
endif()
