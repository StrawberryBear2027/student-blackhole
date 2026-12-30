cmake_minimum_required(VERSION 3.21)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(StudentBlackhole LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(USE_AUDIO OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE)
set(USE_EXTERNAL_GLFW OFF CACHE STRING "" FORCE)
add_subdirectory(vendor/raylib EXCLUDE_FROM_ALL)

add_library(blackhole_model STATIC student_blackhole/model.cpp)
target_include_directories(blackhole_model PUBLIC student_blackhole)

add_library(blackhole_render STATIC student_blackhole/cinema.cpp)
target_link_libraries(blackhole_render PUBLIC blackhole_model raylib)

add_executable(student_blackhole student_blackhole/main.cpp)
target_link_libraries(student_blackhole PRIVATE blackhole_render)

add_executable(model_tests tests/model-tests.cpp)
target_link_libraries(model_tests PRIVATE blackhole_model)

add_executable(index_demo EXCLUDE_FROM_ALL tests/index-demo.cpp)
target_link_libraries(index_demo PRIVATE blackhole_render)

if(MSVC)
    foreach(target blackhole_model blackhole_render student_blackhole model_tests index_demo)
        target_compile_options(${target} PRIVATE /W4 /permissive- /source-charset:.936)
    endforeach()
endif()

enable_testing()
add_test(NAME model_tests COMMAND model_tests)
