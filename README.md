# pntr_peanutgb

[![Build](https://github.com/RobLoach/pntr_peanutgb/actions/workflows/build.yml/badge.svg)](https://github.com/RobLoach/pntr_peanutgb/actions/workflows/build.yml)

[Peanut-GB](https://github.com/deltabeard/Peanut-GB) Game Boy emulator for [pntr](https://github.com/RobLoach/pntr).

![Screenshot](screenshot.png)

## Usage

``` c
#define PNTR_PEANUTGB_IMPLEMENTATION
#include "pntr_peanutgb.h"

struct gb_s* gb = pntr_load_peanutgb("game.gb");
pntr_peanutgb_load_save_file(gb, "game.sav");

// 60 times a second...
pntr_update_peanutgb(gb);
pntr_draw_peanutgb(screen, gb, 0, 0);

pntr_peanutgb_save_file(gb, "game.sav");
pntr_unload_peanutgb(gb);
```

## API

``` c
struct gb_s* pntr_load_peanutgb(const char* fileName);
struct gb_s* pntr_load_peanutgb_from_memory(void* data, unsigned int size);
void pntr_unload_peanutgb(struct gb_s* gb);
bool pntr_update_peanutgb(struct gb_s* gb);
int pntr_peanutgb_width();
int pntr_peanutgb_height();
void pntr_draw_peanutgb(pntr_image* dst, struct gb_s* gb, int posX, int posY);
void pntr_draw_peanutgb_scaled(pntr_image* dst, struct gb_s* gb, int posX, int posY, float scaleX, float scaleY, float offsetX, float offsetY, pntr_filter filter);
void pntr_peanutgb_set_palette(struct gb_s* gb, pntr_color col1, pntr_color col2, pntr_color col3, pntr_color col4);
pntr_image* pntr_peanutgb_image(struct gb_s* gb);
void* pntr_peanutgb_save_data(struct gb_s* gb, unsigned int* size);
bool pntr_peanutgb_load_save_data(struct gb_s* gb, const void* data, unsigned int size);
bool pntr_peanutgb_save_file(struct gb_s* gb, const char* fileName);
bool pntr_peanutgb_load_save_file(struct gb_s* gb, const char* fileName);
const int16_t* pntr_peanutgb_audio(struct gb_s* gb, int* frameCount);
int pntr_peanutgb_audio_sample_rate(void);
void pntr_peanutgb_event(struct gb_s* gb, pntr_app_event* event);
```

`pntr_load_peanutgb_from_memory()` takes ownership of the ROM data, even when loading fails. `pntr_peanutgb_event()` is available when [pntr_app](https://github.com/RobLoach/pntr_app) is included first.

## Sound

Sound is opt-in. Define `PNTR_PEANUTGB_ENABLE_SOUND` before the implementation to emulate it with [minigb_apu](https://github.com/deltabeard/Peanut-GB/tree/master/examples/sdl2/minigb_apu):

``` c
#define PNTR_PEANUTGB_ENABLE_SOUND
#define PNTR_PEANUTGB_IMPLEMENTATION
#include "pntr_peanutgb.h"

pntr_update_peanutgb(gb);

int frameCount;
const int16_t* samples = pntr_peanutgb_audio(gb, &frameCount);
// Play frameCount interleaved stereo samples at pntr_peanutgb_audio_sample_rate()...
```

Without it, `pntr_peanutgb_audio()` returns `NULL`, and `pntr_peanutgb_audio_sample_rate()` returns `0`.

## Controls

| Game Boy | Keyboard | Gamepad |
| -------- | -------- | ------- |
| D-Pad | Arrow keys | D-Pad |
| A | X, A | B, X |
| B | Z, S | A, Y |
| Start | Enter | Start |
| Select | Shift, Backspace | Select |
| Reset | R | Menu |

In the demo, hold Space to fast forward. Battery saves are written next to the ROM as a `.sav` file.

## Build

Peanut-GB is a git submodule, so clone with `--recursive`, or run:

```
git submodule update --init
```

Then build:

```
cmake -B build
cmake --build build
```

Each target can be toggled with `PNTR_PEANUTGB_BUILD_SDL`, `PNTR_PEANUTGB_BUILD_RAYLIB`, `PNTR_PEANUTGB_BUILD_RGFW`, `PNTR_PEANUTGB_BUILD_CLI`, `PNTR_PEANUTGB_BUILD_LIBRETRO` and `PNTR_PEANUTGB_BUILD_WEB`.

## Web

```
emcmake cmake -B build -DPNTR_PEANUTGB_BUILD_RAYLIB=OFF
cmake --build build
```

## License

[MIT](LICENSE)

When sound is enabled, this includes [minigb_apu](Peanut-GB/examples/sdl2/minigb_apu/LICENSE), which is MIT licensed, Copyright (c) 2017 Alex Baines and Copyright (c) 2019 Mahyar Koshkouei.
