# ATLAS: the graphics core and (later) the lessons.
# course/igme309 is not part of this build; it uses the openFrameworks Project Generator.
#
# With openFrameworks (a nightly package, or 0.12.2 once released; 0.12.1 has no CMake support):
#   cmake -S . -B build -DOF_ROOT=C:/path/to/openFrameworks
#   cmake --build build --config Release
#
# Without openFrameworks (the check build that CI runs; it opens no window):
#   cmake -S . -B build-check -DATLAS_ENGINE=stub
#   cmake --build build-check && ctest --test-dir build-check --output-on-failure
cmake_minimum_required(VERSION 3.22)
project(ATLAS LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ATLAS_ENGINE "of" CACHE STRING "Engine under the graphics core: of (openFrameworks) or stub (headless check build)")
set_property(CACHE ATLAS_ENGINE PROPERTY STRINGS of stub)
set(OF_ROOT "" CACHE PATH "Folder of the unpacked openFrameworks package (needed when ATLAS_ENGINE=of)")
option(ATLAS_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC and Clang)" OFF)

enable_testing()
add_subdirectory(core)
