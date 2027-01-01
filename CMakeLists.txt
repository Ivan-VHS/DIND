cmake_minimum_required(VERSION 3.24)
project(DINDStudio VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets Multimedia MultimediaWidgets)

option(DIND_ENABLE_NATIVE_EFFECTS "Enable trusted, hash-pinned native effect DLL/SO/dylib modules" OFF)
set(DIND_REAPER_SOURCE_DIR "" CACHE PATH
    "Optional local Reaper checkout providing the shared native-module loader")
if(DIND_ENABLE_NATIVE_EFFECTS)
    if(DIND_REAPER_SOURCE_DIR)
        get_filename_component(_dind_reaper_source "${DIND_REAPER_SOURCE_DIR}" REALPATH)
        if(NOT EXISTS "${_dind_reaper_source}/src/native_module.c"
            OR NOT EXISTS "${_dind_reaper_source}/src/sha256.c"
            OR NOT EXISTS "${_dind_reaper_source}/include/reaper/native_module.h")
            message(FATAL_ERROR
                "DIND_REAPER_SOURCE_DIR must contain Reaper's native_module.c, sha256.c and public headers")
        endif()
        if(NOT TARGET reaper_native_module)
            enable_language(C)
            if(NOT TARGET reaper_sha256)
                add_library(reaper_sha256 STATIC "${_dind_reaper_source}/src/sha256.c")
                target_include_directories(reaper_sha256 PUBLIC "${_dind_reaper_source}/include")
                set_target_properties(reaper_sha256 PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
            endif()
            add_library(reaper_native_module STATIC "${_dind_reaper_source}/src/native_module.c")
            target_include_directories(reaper_native_module PUBLIC "${_dind_reaper_source}/include")
            target_link_libraries(reaper_native_module PUBLIC reaper_sha256 ${CMAKE_DL_LIBS})
            set_target_properties(reaper_native_module PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
        endif()
    endif()
    if(NOT TARGET reaper_native_module)
        message(FATAL_ERROR
            "DIND_ENABLE_NATIVE_EFFECTS requires a Reaper checkout exporting reaper_native_module; "
            "set DIND_REAPER_SOURCE_DIR to that checkout")
    endif()
endif()

# The Reaper-owned data catalogue is the single source for all 50 animation
# commands shown by the Win32 host and the Qt DIND Studio workbench.
set(DIND_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(DIND_GENERATED_HEADER "${DIND_GENERATED_DIR}/animation_controls.generated.h")
file(MAKE_DIRECTORY "${DIND_GENERATED_DIR}")
add_custom_command(
    OUTPUT "${DIND_GENERATED_HEADER}"
    COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_native_animation.py"
            --output "${DIND_GENERATED_HEADER}"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_native_animation.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/native_gui/animation_panel_data.rpr"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM
)
add_custom_target(dind-animation-catalog DEPENDS "${DIND_GENERATED_HEADER}")

# Shared native animation domain core. It is linked into the one DIND Studio
# process; the historical Win32 host remains a separate platform adapter.
add_library(dind_animation_core STATIC native_gui/animation_core.c)
add_dependencies(dind_animation_core dind-animation-catalog)
target_include_directories(dind_animation_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/native_gui"
    "${DIND_GENERATED_DIR}"
)
set_target_properties(dind_animation_core PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
if(MSVC)
    target_compile_options(dind_animation_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(dind_animation_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    target_link_libraries(dind_animation_core PUBLIC m)
endif()

add_library(dind_project_model
    native/src/project.cpp
    native/include/dind/project.hpp
)
target_include_directories(dind_project_model PUBLIC native/include)
target_link_libraries(dind_project_model PUBLIC Qt6::Core)
target_compile_features(dind_project_model PUBLIC cxx_std_20)

if(DIND_ENABLE_NATIVE_EFFECTS)
    add_library(dind_native_effects
        native/src/native_effect.cpp
        native/include/dind/native_effect.hpp
        native/include/dind/native_effect_api.h
    )
    target_include_directories(dind_native_effects PUBLIC native/include)
    target_link_libraries(dind_native_effects PUBLIC Qt6::Core reaper_native_module)
    target_compile_features(dind_native_effects PUBLIC cxx_std_20)
    if(MSVC)
        target_compile_options(dind_native_effects PRIVATE /W4 /WX /utf-8)
    else()
        target_compile_options(dind_native_effects PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    install(TARGETS dind_native_effects ARCHIVE DESTINATION lib)
    install(FILES
        native/include/dind/native_effect.hpp
        native/include/dind/native_effect_api.h
        DESTINATION include/dind
    )
endif()

add_executable(dind-studio
    native/src/main.cpp
    native/src/animation_workspace.cpp
    native/include/dind/animation_workspace.hpp
)
add_dependencies(dind-studio dind-animation-catalog)
target_include_directories(dind-studio PRIVATE
    native/include
    native_gui
    "${DIND_GENERATED_DIR}"
)
target_link_libraries(dind-studio PRIVATE
    dind_project_model
    dind_animation_core
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)

if(MSVC)
    target_compile_options(dind_project_model PRIVATE /W4 /WX /utf-8)
    target_compile_options(dind-studio PRIVATE /W4 /WX /utf-8)
else()
    target_compile_options(dind_project_model PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    target_compile_options(dind-studio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

include(CTest)
if(BUILD_TESTING AND DIND_ENABLE_NATIVE_EFFECTS)
    add_library(dind-test-native-effect SHARED native/tests/native_effect_fixture.cpp)
    target_include_directories(dind-test-native-effect PRIVATE native/include)
    target_compile_features(dind-test-native-effect PRIVATE cxx_std_20)

    add_executable(dind-native-effect-tests native/tests/native_effect_tests.cpp)
    target_link_libraries(dind-native-effect-tests PRIVATE dind_native_effects reaper_sha256)
    add_dependencies(dind-native-effect-tests dind-test-native-effect)
    if(MSVC)
        target_compile_options(dind-native-effect-tests PRIVATE /W4 /WX /utf-8)
    else()
        target_compile_options(dind-native-effect-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(
        NAME dind.native-effect-dll-abi-v1
        COMMAND dind-native-effect-tests "$<TARGET_FILE:dind-test-native-effect>"
    )
endif()

if(BUILD_TESTING)
    add_executable(dind-project-tests native/tests/project_tests.cpp)
    target_link_libraries(dind-project-tests PRIVATE dind_project_model Qt6::Core)
    add_test(NAME dind.project-model COMMAND dind-project-tests)

    add_executable(dind-animation-core-tests native_gui/tests/test_animation_core.c)
    add_dependencies(dind-animation-core-tests dind-animation-catalog)
    target_include_directories(dind-animation-core-tests PRIVATE
        native_gui
        "${DIND_GENERATED_DIR}"
    )
    target_link_libraries(dind-animation-core-tests PRIVATE dind_animation_core)
    if(MSVC)
        target_compile_options(dind-animation-core-tests PRIVATE /W4 /UNDEBUG /utf-8)
    else()
        target_compile_options(dind-animation-core-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME dind.animation-core COMMAND dind-animation-core-tests)
endif()

# Optional Zig rational-timebase validation for the Qt project model.
option(DIND_ENABLE_ZIG_TIMEBASE_ABI "Validate project clip extents through the Zig rational timebase ABI" OFF)
set(DIND_ZIG_TARGET "" CACHE STRING "Zig target triple matching the active CMake toolchain (optional)")
if(DIND_ENABLE_ZIG_TIMEBASE_ABI)
    find_program(DIND_ZIG_EXECUTABLE NAMES zig)
    if(NOT DIND_ZIG_EXECUTABLE)
        message(FATAL_ERROR "DIND_ENABLE_ZIG_TIMEBASE_ABI requires Zig 0.17.1 or newer on PATH")
    endif()
    if(CMAKE_CROSSCOMPILING AND DIND_ZIG_TARGET STREQUAL "")
        message(FATAL_ERROR "Set DIND_ZIG_TARGET when enabling Zig for a cross-compiled build")
    endif()
    set(DIND_ZIG_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zig-native")
    if(WIN32)
        set(DIND_ZIG_ARCHIVE "${DIND_ZIG_PREFIX}/lib/ivhs_dind_zig.lib")
    else()
        set(DIND_ZIG_ARCHIVE "${DIND_ZIG_PREFIX}/lib/libivhs_dind_zig.a")
    endif()
    set(DIND_ZIG_BUILD_ARGUMENTS --prefix "${DIND_ZIG_PREFIX}")
    if(NOT DIND_ZIG_TARGET STREQUAL "")
        list(APPEND DIND_ZIG_BUILD_ARGUMENTS "-Dtarget=${DIND_ZIG_TARGET}")
    endif()
    add_custom_command(
        OUTPUT "${DIND_ZIG_ARCHIVE}"
        COMMAND "${DIND_ZIG_EXECUTABLE}" fmt --check build.zig src/root.zig
        COMMAND "${DIND_ZIG_EXECUTABLE}" build test --summary all
        COMMAND "${DIND_ZIG_EXECUTABLE}" build ${DIND_ZIG_BUILD_ARGUMENTS} --summary all
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/zig"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/build.zig"
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/src/root.zig"
        VERBATIM
    )
    add_custom_target(dind_zig_timebase_build DEPENDS "${DIND_ZIG_ARCHIVE}")
    add_library(dind_zig_timebase STATIC IMPORTED GLOBAL)
    set_target_properties(dind_zig_timebase PROPERTIES
        IMPORTED_LOCATION "${DIND_ZIG_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/zig/include"
    )
    add_dependencies(dind_project_model dind_zig_timebase_build)
    target_include_directories(dind_project_model PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/zig/include")
    target_compile_definitions(dind_project_model PRIVATE DIND_USE_ZIG_TIMEBASE_ABI=1)
    target_link_libraries(dind_project_model PUBLIC dind_zig_timebase)
    if(BUILD_TESTING)
        add_executable(dind-zig-abi-tests native/tests/zig_abi_smoke.cpp)
        target_link_libraries(dind-zig-abi-tests PRIVATE dind_project_model)
        add_dependencies(dind-zig-abi-tests dind_zig_timebase_build)
        add_test(NAME dind-zig-project-timebase COMMAND dind-zig-abi-tests)
    endif()
endif()
