# Top-level build file. CMake reads this first and follows the add_subdirectory() calls.
cmake_minimum_required(VERSION 3.25)

project(light_painting_drone
    VERSION 0.1.0
    DESCRIPTION "Light-painting drone: C++ engine + simulator, Python tools"
    LANGUAGES CXX)

# Modern C++ only: C++20, no compiler-specific language extensions.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# One place for compiler warnings. Every target of ours links this, so the rules are the same
# everywhere. Warnings are treated as errors: a mistake stops the build instead of hiding in output.
add_library(lpd_warnings INTERFACE)
if(MSVC)
    target_compile_options(lpd_warnings INTERFACE /W4 /WX /permissive- /utf-8)
else()
    target_compile_options(lpd_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)
endif()

# Adds the BUILD_TESTING option (ON by default) and the `ctest` test runner.
include(CTest)

add_subdirectory(engine)
