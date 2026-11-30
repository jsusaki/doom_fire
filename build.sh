#!/bin/sh
# usage: ./build.sh        build
#        ./build.sh run    build, then run
set -e
cd "$(dirname "$0")"
[ -f build/CMakeCache.txt ] || cmake -B build
cmake --build build
if [ "$1" = run ]; then
    # Visual Studio puts the exe in build/Debug, Linux/MinGW in build/
    if [ -f build/Debug/doom_fire.exe ]; then exec build/Debug/doom_fire.exe; else exec build/doom_fire; fi
fi