# doom_fire

The [Doom fire algorithm](https://fabiensanglard.net/doom_fire_psx), rendered with SDL3.

## Build

You need CMake 3.24 or newer and a C compiler. 
CMake uses an installed SDL3 if it can find one. 
If it can't, it downloads and builds SDL3 as a shared library.

```sh
cmake -B build
cmake --build build
```

**Windows**: works with MSVC (Visual Studio) or MinGW (MSYS2 UCRT64).

## Run

The program is `build/doom_fire` (Linux, MinGW) or `build\Debug\doom_fire.exe` (Visual Studio).

| Key | Action |
|---|---|
| TAB | start/stop the fire |
| LEFT / RIGHT | wind |
| UP / DOWN | flame height |
| SPACE | reset |
| 1–4 | palette |
| ESC | quit |
