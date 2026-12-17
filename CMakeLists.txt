cmake_minimum_required(VERSION 3.16)
project(HoloCockpit3D VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -Wall -Wextra -Wpedantic")

include_directories(${CMAKE_SOURCE_DIR}/include)
find_package(Threads REQUIRED)

add_library(holocockpit SHARED src/sdk/holocockpit_c_api.cpp)

add_executable(holocockpit_demo apps/main.cpp)

add_executable(holocockpit_sdk_client apps/sdk_client_demo.cpp)
target_link_libraries(holocockpit_sdk_client PRIVATE holocockpit)

add_executable(holocockpit_rtos_bench apps/realtime_ecu_benchmark.cpp)
target_link_libraries(holocockpit_rtos_bench PRIVATE holocockpit Threads::Threads)

add_executable(holocockpit_render apps/render_hologram_preview.cpp)

enable_testing()
add_executable(holocockpit_tests tests/test_holocockpit.cpp)
add_test(NAME SpatialAndHmiTests COMMAND holocockpit_tests)

add_executable(cacheline_benchmark apps/cacheline_benchmark.cpp)
add_executable(test_spsc_concurrency tests/test_spsc_concurrency.cpp)
add_test(NAME SpscConcurrencyTest COMMAND test_spsc_concurrency)
