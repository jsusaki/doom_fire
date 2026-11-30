cmake_minimum_required(VERSION 3.24)
project(doom_fire C)

set(CMAKE_C_STANDARD 99)

# Puts SDL3.dll next to doom_fire.exe on Windows (Linux finds libSDL3.so through the rpath).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Use an installed SDL3 if CMake can find one, otherwise download and build it.
include(FetchContent)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz
    FIND_PACKAGE_ARGS CONFIG)
FetchContent_MakeAvailable(SDL3)

add_executable(doom_fire src/main.c)
target_link_libraries(doom_fire PRIVATE SDL3::SDL3)
