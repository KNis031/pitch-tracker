cmake_minimum_required(VERSION 3.22)
project(pitch_tracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)  # plain -std=c++20, not GNU dialect
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Defines BUILD_TESTING (ON by default) and enables ctest from the build root.
include(CTest)

# Compiler warnings for our own targets only (link PRIVATE); third-party code like
# Catch2 keeps its defaults. MSVC uses /W4, GCC/Clang the -W flags.
add_library(pitch_warnings INTERFACE)
target_compile_options(pitch_warnings INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion>
)

# Off locally so a new warning doesn't block experimenting; CI turns it on.
option(PITCH_WERROR "Treat warnings in our own targets as errors" OFF)
if(PITCH_WERROR)
    target_compile_options(pitch_warnings INTERFACE $<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>)
endif()

add_subdirectory(core)
# add_subdirectory(plugin)  # B3
