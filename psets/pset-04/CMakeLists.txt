cmake_minimum_required(VERSION 3.16)
project(invasores CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CON_SANITIZERS "Activar AddressSanitizer y UBSan" OFF)
option(CON_TSAN "Activar ThreadSanitizer" OFF)

if(CON_SANITIZERS AND CON_TSAN)
    message(FATAL_ERROR "No actives CON_SANITIZERS y CON_TSAN al mismo tiempo")
endif()

add_library(invasores_lib INTERFACE)
target_include_directories(invasores_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(invasores_lib INTERFACE -Wall -Wextra -g)

if(CON_SANITIZERS)
    target_compile_options(invasores_lib INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(invasores_lib INTERFACE -fsanitize=address,undefined)
endif()

if(CON_TSAN)
    target_compile_options(invasores_lib INTERFACE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(invasores_lib INTERFACE -fsanitize=thread)
endif()

find_package(Threads REQUIRED)
target_link_libraries(invasores_lib INTERFACE Threads::Threads)

# Ejecutables principales (se agregan cuando existan sus .cpp)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
    add_executable(invasores src/main.cpp)
    target_link_libraries(invasores PRIVATE invasores_lib)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/src/simulacion.cpp)
    add_executable(simulacion src/simulacion.cpp)
    target_link_libraries(simulacion PRIVATE invasores_lib)
endif()

# GoogleTest
include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
if(TEST_SOURCES)
    add_executable(pruebas ${TEST_SOURCES})
    target_link_libraries(pruebas PRIVATE invasores_lib GTest::gtest_main)
    gtest_discover_tests(pruebas)
endif()