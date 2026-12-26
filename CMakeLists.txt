# ATLAS: the graphics core, and the examples and lessons that draw with it.
# course/igme309 is not part of this build; it uses the openFrameworks Project Generator.
#
# With openFrameworks (a nightly package, or 0.12.2 once released; 0.12.1 has no CMake support):
#   cmake -S . -B build -DOF_ROOT=C:/path/to/openFrameworks
#   cmake --build build --config Release
#
# Without openFrameworks (the check build that CI runs; it opens no window). It needs glm: on Ubuntu, apt install libglm-dev.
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

# This is here and not in core/, because openFrameworks' CMake files set variables that every folder with an app needs.
if(ATLAS_ENGINE STREQUAL "of")
    # openFrameworks, as released, through its own CMake files. Nothing in OF_ROOT is changed.
    set(_of_cmake "${OF_ROOT}/libs/openFrameworksCompiled/project/CMake/openFrameworks.cmake")
    if(NOT EXISTS "${_of_cmake}")
        message(FATAL_ERROR
            "ATLAS_ENGINE=of needs an openFrameworks package that has CMake support.\n"
            "  Looked for: ${_of_cmake}\n"
            "  Pass -DOF_ROOT=<folder of the unpacked package>. openFrameworks 0.12.1 does not have these files; "
            "use a nightly package (or 0.12.2 once it is released). See core/README.md.\n"
            "  To build without openFrameworks, pass -DATLAS_ENGINE=stub.")
    endif()
    include("${_of_cmake}")
endif()

enable_testing()
add_subdirectory(core)
add_subdirectory(lessons)
