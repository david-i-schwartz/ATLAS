# The examples and lessons that draw through the graphics core and use the physics library.
#   atlas_add_example(<name> <test file>)    builds src/main.cpp as an app, and tests/<test file> as a test
function(atlas_add_example name test)
    atlas_add_app(${name} SOURCES src/main.cpp)
    target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/physics/include)
    if(ATLAS_ENGINE STREQUAL "stub")
        atlas_add_app(${name}_test SOURCES tests/${test} ${PROJECT_SOURCE_DIR}/physics/tests/main.cpp)
        target_include_directories(${name}_test PRIVATE ${PROJECT_SOURCE_DIR}/physics/include)
        add_test(NAME ${name}.test COMMAND ${name}_test)
        add_test(NAME ${name}.120_frames COMMAND ${name} --frames 120)
        set_tests_properties(${name}.120_frames PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
    endif()
endfunction()

add_subdirectory(concepts/physics-billiards)
add_subdirectory(concepts/physics-crate-stack)
add_subdirectory(concepts/physics-ragdoll)
