cmake_minimum_required(VERSION 3.20)

project(DINDStopMotionCore VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(DIND_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(DIND_GENERATED_HEADER "${DIND_GENERATED_DIR}/animation_controls.generated.h")
file(MAKE_DIRECTORY "${DIND_GENERATED_DIR}")

execute_process(
    COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_native_animation.py"
            --output "${DIND_GENERATED_HEADER}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
    RESULT_VARIABLE DIND_CATALOG_RESULT
    OUTPUT_VARIABLE DIND_CATALOG_OUTPUT
    ERROR_VARIABLE DIND_CATALOG_ERROR
)
if(NOT DIND_CATALOG_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not generate native animation catalog: ${DIND_CATALOG_ERROR}")
endif()
message(STATUS "${DIND_CATALOG_OUTPUT}")

add_library(dind_animation_core STATIC animation_core.c)
target_include_directories(dind_animation_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${DIND_GENERATED_DIR}"
)
if(MSVC)
    target_compile_options(dind_animation_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(dind_animation_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    target_link_libraries(dind_animation_core PUBLIC m)
endif()


set_target_properties(dind_animation_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
add_library(dind_reaper_provider SHARED reaper_provider.c reaper_provider.h)
target_link_libraries(dind_reaper_provider PRIVATE dind_animation_core)
target_include_directories(dind_reaper_provider PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/reaper/include")
target_compile_definitions(dind_reaper_provider PRIVATE DIND_REAPER_PROVIDER_BUILD=1)
if(MSVC)
    target_compile_options(dind_reaper_provider PRIVATE /W4 /utf-8)
else()
    target_compile_options(dind_reaper_provider PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(WIN32)
    add_executable(dind-stopmotion WIN32 animation_app_win32.c)
    target_include_directories(dind-stopmotion PRIVATE "${DIND_GENERATED_DIR}")
    target_link_libraries(dind-stopmotion PRIVATE
        dind_animation_core
        comdlg32
        shell32
        ole32
        vfw32
        gdi32
        user32
    )
    target_compile_definitions(dind-stopmotion PRIVATE
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
    )
    if(MSVC)
        target_compile_options(dind-stopmotion PRIVATE /W4 /utf-8)
    endif()
    install(TARGETS dind-stopmotion RUNTIME DESTINATION bin)
endif()

enable_testing()
add_executable(dind-animation-core-tests tests/test_animation_core.c)
target_include_directories(dind-animation-core-tests PRIVATE "${DIND_GENERATED_DIR}")
target_link_libraries(dind-animation-core-tests PRIVATE dind_animation_core)
if(MSVC)
    target_compile_options(dind-animation-core-tests PRIVATE /W4 /UNDEBUG /utf-8)
else()
    target_compile_options(dind-animation-core-tests PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
    )
endif()
add_test(NAME dind-animation-core COMMAND dind-animation-core-tests)

add_executable(dind-reaper-provider-tests tests/test_reaper_provider.c)
target_link_libraries(dind-reaper-provider-tests PRIVATE dind_reaper_provider)
if(MSVC)
    target_compile_options(dind-reaper-provider-tests PRIVATE /W4 /UNDEBUG /utf-8)
else()
    target_compile_options(dind-reaper-provider-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
endif()
add_test(NAME dind-reaper-provider-abi-v1 COMMAND dind-reaper-provider-tests)
