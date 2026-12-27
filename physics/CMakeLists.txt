# The physics library: headers only, C++17 and glm, with no graphics.
#
# On its own, with its tests (no openFrameworks needed):
#   cmake -S physics -B build-physics
#   cmake --build build-physics --config Release
#   ctest --test-dir build-physics -C Release --output-on-failure
#
# Needs glm. On Ubuntu: apt install libglm-dev. Anywhere else, pass -DATLAS_GLM_DIR=<folder that holds glm/glm.hpp>.
cmake_minimum_required(VERSION 3.22)
project(ATLAS_PHYSICS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(ATLAS_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC and Clang)" OFF)
set(ATLAS_GLM_DIR "" CACHE PATH "Folder that holds glm/glm.hpp, if CMake can't find glm by itself")

add_library(atlas_physics INTERFACE)
target_include_directories(atlas_physics INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(ATLAS_GLM_DIR)
    target_include_directories(atlas_physics SYSTEM INTERFACE ${ATLAS_GLM_DIR})
else()
    find_package(glm REQUIRED)
    target_link_libraries(atlas_physics INTERFACE glm::glm)
endif()

enable_testing()
add_executable(atlas_test_physics
    tests/main.cpp tests/test_steps.cpp tests/test_overlap2d.cpp tests/test_bounce2d.cpp
    tests/test_contacts2d.cpp tests/test_friction2d.cpp tests/test_world2d.cpp tests/test_convex2d.cpp
    tests/test_turning3d.cpp tests/test_contacts3d.cpp tests/test_world3d.cpp
    tests/test_pairs.cpp tests/test_sweep2d.cpp tests/test_springs.cpp
    tests/test_closest.cpp tests/test_overlap3d.cpp tests/test_rays.cpp
    tests/test_joints2d.cpp tests/test_joints3d.cpp
    tests/test_steering.cpp
    tests/test_particles.cpp
    tests/test_trees.cpp
    tests/test_hull.cpp
    tests/test_convex3d.cpp
    tests/test_moving.cpp
    tests/test_fast.cpp tests/test_shapes3.cpp tests/test_ball_limits.cpp
    tests/test_pid.cpp tests/test_adaptive.cpp
    tests/test_gravity.cpp
    tests/test_bsp.cpp
    tests/test_linkage.cpp
    tests/test_browser_cases.cpp)
# core/include is only for the small test framework, atlas/test.h
target_include_directories(atlas_test_physics PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core/include)
target_compile_definitions(atlas_test_physics PRIVATE ATLAS_CASES="${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/")
target_link_libraries(atlas_test_physics PRIVATE atlas_physics)
if(WIN32)
    target_sources(atlas_test_physics PRIVATE tests/windows_names.cpp)
endif()
if(MSVC)
    target_compile_options(atlas_test_physics PRIVATE /W4 /WX)
else()
    target_compile_options(atlas_test_physics PRIVATE -Wall -Wextra -Werror)
    if(ATLAS_SANITIZE)
        target_compile_options(atlas_test_physics PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(atlas_test_physics PRIVATE -fsanitize=address,undefined)
    endif()
endif()
add_test(NAME physics COMMAND atlas_test_physics)
