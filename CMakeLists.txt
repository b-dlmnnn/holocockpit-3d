cmake_minimum_required(VERSION 3.16)
project(HoloCockpit3D VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -Wall -Wextra -Wpedantic")

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(holocockpit_demo apps/main.cpp)
add_executable(holocockpit_render apps/render_hologram_preview.cpp)

enable_testing()
add_executable(holocockpit_tests tests/test_holocockpit.cpp)
add_test(NAME SpatialAndHmiTests COMMAND holocockpit_tests)
