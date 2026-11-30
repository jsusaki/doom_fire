/*
   Doom Fire Algorithm 
   https://fabiensanglard.net/doom_fire_psx
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL3/SDL.h>

#include "defs.h"

#define WIDTH   (200 / 2)
#define HEIGHT  (320 / 2)
#define SCALE   4
#define FPS     60

static const f64 target_frame = 1.0 / FPS; // ~0.0167s

#define FIRE_W WIDTH
#define FIRE_H HEIGHT
#define FIRE_PALETTE_SIZE 37

static const u32 fire_palettes[][FIRE_PALETTE_SIZE] = {
    {   // doom
        0x070707, 0x1F0303, 0x2F0C03, 0x470B03, 0x571403, 0x671C03, 0x771C03,
        0x8F2403, 0x9F2C03, 0xAF3C03, 0xBF4403, 0xC74403, 0xDF4C03, 0xDF5403,
        0xDF5403, 0xD75D03, 0xD75D03, 0xD76206, 0xCF6B06, 0xCF7306, 0xCF7B06,
        0xCF820A, 0xC7820A, 0xC78B0A, 0xC7920D, 0xBF9B0D, 0xBF9B0D, 0xBFA311,
        0xBFA311, 0xBFAC14, 0xB7AD14, 0xB7B714, 0xB7B718, 0xCFCF37, 0xDFDF58,
        0xEFEF7A, 0xFFFFFF 
    },
    {   // ibis
        0x070707, 0x090708, 0x0B0608, 0x0E0608, 0x100509, 0x12040A, 0x14040A,
        0x1A040B, 0x21050D, 0x27050E, 0x2D050F, 0x340611, 0x3A0612, 0x450714,
        0x4F0716, 0x5A0818, 0x65091A, 0x6F091C, 0x7A0A1E, 0x880B21, 0x960C24,
        0xA40E28, 0xB20F2B, 0xC0102E, 0xCC1432, 0xD81835, 0xE41C38, 0xF0203C,
        0xF52E4B, 0xFA3C5B, 0xFF4A6A, 0xFF5F7E, 0xFF7592, 0xFF8AA6, 0xFFACC0,
        0xFFCEDA, 0xFFF0F4 
    },
    {   // teal
        0x070707, 0x07090A, 0x060B0C, 0x060D0F, 0x050E12, 0x051015, 0x041217,
        0x04141A, 0x041A22, 0x05202A, 0x062632, 0x062C3A, 0x063242, 0x07384A,
        0x08434F, 0x0A4E55, 0x0B595A, 0x0C645F, 0x0E6F65, 0x0F7A6A, 0x198970,
        0x229877, 0x2CA67D, 0x35B584, 0x3FC48A, 0x56CC94, 0x6CD59F, 0x83DEAA,
        0x9AE6B4, 0xA6DAC3, 0xB2CED2, 0xBDC2E1, 0xC9B6F0, 0xDEBFE8, 0xF2C8E0,
        0xF8E4F0, 0xFFFFFF 
    },
    {   // scarlet rot
        0x070707, 0x0A0708, 0x0D0609, 0x10060A, 0x14060C, 0x17050D, 0x1A050E,
        0x210610, 0x270611, 0x2E0613, 0x350715, 0x3B0816, 0x420818, 0x4D0919,
        0x590B1B, 0x640C1C, 0x6F0D1D, 0x7B0F1F, 0x861020, 0x93121F, 0xA0151E,
        0xAE171E, 0xBB1A1D, 0xC81C1C, 0xD2231C, 0xDC2A1C, 0xE6311C, 0xF0381C,
        0xF54526, 0xFA5130, 0xFF5E3A, 0xFF7353, 0xFF876B, 0xFF9C84, 0xFFB7A4,
        0xFFD2C4, 0xFFEDE4 
    },
};

static struct State
{
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;
    bool          is_running;
    u32           framebuffer[WIDTH * HEIGHT];
    u8            fire_pixels[FIRE_W * FIRE_H];
    s32           wind;
    s32           flame_spread;
    bool          flame_start;
    s32           palette;
} state;

// https://en.wikipedia.org/wiki/Xorshift
u32 xorshift32(void)
{
    static u32 x = 1; // seed must be non-zero
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

void set_pixel(s32 x, s32 y, u32 color)
{
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    state.framebuffer[y * WIDTH + x] = color;
}

void clear(u32 color)
{
    for (s32 i = 0; i < WIDTH * HEIGHT; i++)
        state.framebuffer[i] = color;
}

// Doom Fire Algorithm
void fire_init(void)
{
    for (s32 i = 0; i < FIRE_W * FIRE_H; i++)
        state.fire_pixels[i] = 0;
    
    for (s32 i = 0; i < FIRE_W; i++)                                                     // 0. Set bottom row with maximum heat
        state.fire_pixels[(FIRE_H - 1) * FIRE_W + i] = FIRE_PALETTE_SIZE - 1;

    state.wind         = 1;
    state.flame_spread = 3;
    state.palette      = 3; // scarlet rot
    state.flame_start  = true;
}

void fire_update(void)
{
    for (s32 x = 0; x < FIRE_W; x++)
    {
        for (s32 y = 1; y < FIRE_H; y++)
        {
            u8 src   = state.fire_pixels[y * FIRE_W + x];                                // 1. Get the heat value
            s32 rand_idx = (s32)(xorshift32() % (u32)state.flame_spread);                // 2. Generate a random number from 0 to flame_spread - 1
            s32 dst_x    = x - rand_idx + state.wind;                                    // 2. Add flicker that shifts the flame
            if (dst_x < 0 || dst_x >= FIRE_W) continue;                                  // 3. Do not draw flame outside of screen
            u8 decay = rand_idx & 1;                                                     // 5. bitwise AND the random index, 1 if random index is odd, 0 otherwise
            state.fire_pixels[(y - 1) * FIRE_W + dst_x] = src > decay ? src - decay : 0; // 6. If the heat is greater than the decay, set the above pixel = heat - decay. Otherwise set to 0.
        }
    }
}

void fire_render(void)
{
    const u32 *colors = fire_palettes[state.palette];
    for (s32 y = 0; y < FIRE_H; y++)
    {
        for (s32 x = 0; x < FIRE_W; x++)
        {
            u8 idx = state.fire_pixels[y * FIRE_W + x];
            set_pixel(x, y, colors[idx]);
        }
    }
}

// SDL
bool platform_init(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    state.window = SDL_CreateWindow("DOOM FIRE", WIDTH * SCALE, HEIGHT * SCALE, 0);
    if (state.window == NULL)
    {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    state.renderer = SDL_CreateRenderer(state.window, NULL);
    if (state.renderer == NULL)
    {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }

    state.texture = SDL_CreateTexture(state.renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (state.texture == NULL)
    {
        SDL_Log("SDL_CreateTexture failed: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(state.texture, SDL_SCALEMODE_NEAREST);
    state.is_running = true;
    return true;
}

void platform_shutdown(void)
{
    SDL_DestroyTexture(state.texture);
    SDL_DestroyRenderer(state.renderer);
    SDL_DestroyWindow(state.window);
    SDL_Quit();
}

void process_input(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            state.is_running = false;
            break;

        case SDL_EVENT_KEY_DOWN:
            switch (event.key.key)
            {
            case SDLK_ESCAPE: state.is_running = false; break;               // Quit
            
            case SDLK_TAB:    state.flame_start = !state.flame_start; break; // Toggle
            case SDLK_LEFT:   state.wind -= 1; break;
            case SDLK_RIGHT:  state.wind += 1; break;
            case SDLK_UP:     state.flame_spread = SDL_max(state.flame_spread - 1, 1); break; // 0 would divide by zero
            case SDLK_DOWN:   state.flame_spread += 1; break;
            case SDLK_SPACE:  state.wind = 1; state.flame_spread = 3; break; // Teset
            
            case SDLK_1: state.palette = 0; break;
            case SDLK_2: state.palette = 1; break;
            case SDLK_3: state.palette = 2; break;
            case SDLK_4: state.palette = 3; break;

            default: break;
            }
            break;
        default:
            break;
        }
    }
}

void present(void)
{
    SDL_UpdateTexture(state.texture, NULL, state.framebuffer, WIDTH * sizeof(u32));
    SDL_RenderClear(state.renderer);
    SDL_RenderTexture(state.renderer, state.texture, NULL, NULL);
    SDL_RenderPresent(state.renderer);
}

int main(void)
{
    if (!platform_init())
    {
        platform_shutdown();
        return 1;
    }

    fire_init();

    while (state.is_running)
    {
        u64 frame_start = SDL_GetPerformanceCounter();

        // Input
        process_input();

        // Update
        if (state.flame_start) 
            fire_update();
        
        // Render
        clear(0x000000);
        fire_render();
        present();

        u64 frame_end  = SDL_GetPerformanceCounter();
        f64 frame_time = (f64)(frame_end - frame_start) / (f64)SDL_GetPerformanceFrequency();
        if (frame_time < target_frame) SDL_Delay((u32)((target_frame - frame_time) * 1000.0));
    }

    platform_shutdown();

    return 0;
}