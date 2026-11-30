@echo off
rem usage: build        build
rem        build run    build, then run
cd /d "%~dp0"
if not exist build\CMakeCache.txt (cmake -B build || exit /b)
cmake --build build || exit /b
if /i not "%1"=="run" exit /b
rem Visual Studio puts the exe in build\Debug, MinGW in build\
if exist build\Debug\doom_fire.exe (build\Debug\doom_fire.exe) else (build\doom_fire.exe)
