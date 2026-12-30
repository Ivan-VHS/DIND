cmake_minimum_required(VERSION 3.24)
project(DINDStudio VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets Multimedia MultimediaWidgets)

add_library(dind_project_model
    native/src/project.cpp
    native/include/dind/project.hpp
)
target_include_directories(dind_project_model PUBLIC native/include)
target_link_libraries(dind_project_model PUBLIC Qt6::Core)
target_compile_features(dind_project_model PUBLIC cxx_std_20)

add_executable(dind-studio
    native/src/main.cpp
)
target_link_libraries(dind-studio PRIVATE
    dind_project_model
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
if(BUILD_TESTING)
    add_executable(dind-project-tests native/tests/project_tests.cpp)
    target_link_libraries(dind-project-tests PRIVATE dind_project_model Qt6::Core)
    if(MSVC)
        target_compile_options(dind-project-tests PRIVATE /UNDEBUG /W4 /utf-8)
    else()
        target_compile_options(dind-project-tests PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Wshadow)
    endif()
    add_test(NAME dind.project-model COMMAND dind-project-tests)
endif()
