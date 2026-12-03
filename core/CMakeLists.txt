# The graphics core. Defines:
#   atlas_add_app(<name> SOURCES <files>...)   an app (a lesson, the demo) that draws through the core
#   atlas_core_math                             header-only target for code and tests that need no window
set(ATLAS_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")
set(ATLAS_CORE_SOURCES
    ${ATLAS_CORE_DIR}/src/fmt.cpp
    ${ATLAS_CORE_DIR}/of/atlas_of.cpp
    CACHE INTERNAL "")

function(atlas_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W3)
    else()
        target_compile_options(${target} PRIVATE -Wall)
        if(ATLAS_SANITIZE)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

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

    # The engine source is compiled into each app, because of_add_app() is the entry point
    # openFrameworks documents. The app lands in <app folder>/bin, as openFrameworks apps do.
    function(atlas_add_app name)
        cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
        set(_sources "")
        foreach(_s ${ARG_SOURCES})
            get_filename_component(_abs "${_s}" ABSOLUTE)
            list(APPEND _sources "${_abs}")
        endforeach()
        of_add_app(${name}
            SOURCES ${_sources} ${ATLAS_CORE_SOURCES}
            ADDONS ofxGui
            PROJECT_DIR ${CMAKE_CURRENT_SOURCE_DIR})
        target_include_directories(${name} PRIVATE ${ATLAS_CORE_DIR}/include)
    endfunction()

elseif(ATLAS_ENGINE STREQUAL "stub")
    # The check build: core/of/ compiled against the openFrameworks API stub from the IGME 309 course.
    # No window, no GPU. It proves the core compiles and forwards correctly; it is not openFrameworks.
    set(ATLAS_OFSTUB_DIR ${PROJECT_SOURCE_DIR}/course/igme309/tools/ofstub CACHE INTERNAL "")
    add_library(atlas_core STATIC ${ATLAS_CORE_SOURCES})
    target_include_directories(atlas_core PUBLIC ${ATLAS_CORE_DIR}/include)
    # SYSTEM: the stub is not held to the core's warning level.
    target_include_directories(atlas_core SYSTEM PUBLIC ${ATLAS_CORE_DIR}/of/stubcheck ${ATLAS_OFSTUB_DIR})
    atlas_warnings(atlas_core)

    function(atlas_add_app name)
        cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
        add_executable(${name} ${ARG_SOURCES})
        target_link_libraries(${name} PRIVATE atlas_core)
        atlas_warnings(${name})
    endfunction()
else()
    message(FATAL_ERROR "ATLAS_ENGINE must be 'of' or 'stub' (got '${ATLAS_ENGINE}')")
endif()

add_subdirectory(demo)

# Tests. They run in the check build, where glm comes from the stub; a real openFrameworks build
# gets its tests when lessons arrive.
if(ATLAS_ENGINE STREQUAL "stub")
    atlas_add_app(atlas_test_node SOURCES tests/test_node.cpp)
    add_test(NAME core.node_and_fmt COMMAND atlas_test_node)

    atlas_add_app(atlas_test_engine_stub SOURCES tests/test_engine_stub.cpp)
    add_test(NAME core.engine_on_stub COMMAND atlas_test_engine_stub)

    add_test(NAME core.demo_120_frames COMMAND atlas_core_demo --frames 120)
    set_tests_properties(core.node_and_fmt core.engine_on_stub core.demo_120_frames
        PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endif()
