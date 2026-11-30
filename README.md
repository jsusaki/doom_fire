# Doom Fire Algorithm

The [Doom Fire Algorithm](https://fabiensanglard.net/doom_fire_psx) rendered with [SDL3](https://wiki.libsdl.org/SDL3/FrontPage).

## Build and Run

You need [CMake 3.24](https://cmake.org/download) or newer and a C compiler. 

CMake uses an installed SDL3 if it can find one. 

If it can't, it downloads and builds SDL3 as a shared library.

Build, or build and run with `run`:

### Linux

```sh
./build.sh
./build.sh run
```

### Windows

```bat
.\build
.\build run
```

## Control

| Key | Action |
|---|---|
| TAB | start/stop the fire |
| LEFT / RIGHT | wind |
| UP / DOWN | flame spread |
| SPACE | reset |
| 1–4 | palette |
| ESC | quit |

## Algorithm

### Palette

The original Doom palette has 37 colors, running from black to white:

```c
static const u32 fire_palette[FIRE_PALETTE_SIZE] = {
    0x070707, 0x1F0303, 0x2F0C03, 0x470B03, 0x571403, 0x671C03, 0x771C03,
    0x8F2403, 0x9F2C03, 0xAF3C03, 0xBF4403, 0xC74403, 0xDF4C03, 0xDF5403,
    0xDF5403, 0xD75D03, 0xD75D03, 0xD76206, 0xCF6B06, 0xCF7306, 0xCF7B06,
    0xCF820A, 0xC7820A, 0xC78B0A, 0xC7920D, 0xBF9B0D, 0xBF9B0D, 0xBFA311,
    0xBFA311, 0xBFAC14, 0xB7AD14, 0xB7B714, 0xB7B718, 0xCFCF37, 0xDFDF58,
    0xEFEF7A, 0xFFFFFF
};
```

### Fire pixels

The fire is a grid of `FIRE_W × FIRE_H` heat values, one byte per pixel:

```c
u8 fire_pixels[FIRE_W * FIRE_H];
```

- Each value is a heat from 0 (cold) to 36 (hottest), and is used directly as an index into the palette.
- The grid is stored row by row, so pixel `(x, y)` is at `fire_pixels[y * FIRE_W + x]`.
- Row 0 is the top of the screen. The bottom row, `FIRE_H - 1`, is the fire source.

### Steps

1. **Initialize:** The bottom row is set to maximum heat and every other cell to 0.

```c
for (s32 i = 0; i < FIRE_W * FIRE_H; i++)
    state.fire_pixels[i] = 0;

// 0 .Set bottom row with maximum heat
for (s32 i = 0; i < FIRE_W; i++)
    state.fire_pixels[(FIRE_H - 1) * FIRE_W + i] = FIRE_PALETTE_SIZE - 1;
```

2. **Update:** Each frame, every cell copies its heat into the row above, shifted sideways at random. (flicker)
As the flame rises, cool the heat until it fades to black.

```c
for (s32 x = 0; x < FIRE_W; x++)
{
    for (s32 y = 1; y < FIRE_H; y++)
    {
        // 1. Get the heat value
        u8 src = state.fire_pixels[y * FIRE_W + x];
        // 2. Generate a random number from 0 to flame_spread - 1
        s32 rand_idx = (s32)(xorshift32() % (u32)state.flame_spread);
        // 3. Add flicker that shifts the flame
        s32 dst_x = x - rand_idx + state.wind;
        // 4. Do not draw flame outside of screen
        if (dst_x < 0 || dst_x >= FIRE_W) continue;
        // 5. 1 if random index is odd, 0 otherwise
        u8 decay = rand_idx & 1;
        // 6. Set the above pixel = heat - decay, or 0 if the heat is used up
        state.fire_pixels[(y - 1) * FIRE_W + dst_x] = src > decay ? src - decay : 0;
    }
}
```

3. **Render:** Each cell's heat is looked up in the palette and drawn as one pixel.

```c
const u32 *colors = fire_palettes[state.palette];
for (s32 y = 0; y < FIRE_H; y++)
{
    for (s32 x = 0; x < FIRE_W; x++)
    {
        u8 idx = state.fire_pixels[y * FIRE_W + x];
        set_pixel(x, y, colors[idx]);
    }
}
```

- `wind`: pushes the flames left or right.
- `flame_spread`: sets how far they jitter sideways.

## References

- [How DOOM fire was done](https://fabiensanglard.net/doom_fire_psx)
- [Game Engine Black Book: DOOM](https://fabiensanglard.net/gebbdoom)
- [DOOM source code](https://github.com/id-Software/DOOM)