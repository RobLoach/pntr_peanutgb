/**********************************************************************************************
*
*   pntr_peanutgb - Peanut-GB Gameboy emulator for pntr.
*
*   Copyright 2023 Rob Loach (@RobLoach)
*
*   DEPENDENCIES:
*       pntr https://github.com/robloach/pntr
*       Peanut-GB https://github.com/deltabeard/peanut-gb
*
*   LICENSE: MIT
*
*   Permission is hereby granted, free of charge, to any person obtaining a copy of this software
*   and associated documentation files (the "Software"), to deal in the Software without
*   restriction, including without limitation the rights to use, copy, modify, merge, publish,
*   distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
*   Software is furnished to do so, subject to the following conditions:
*
*   The above copyright notice and this permission notice shall be included in all copies or
*   substantial portions of the Software.
*
*   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
*   BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
*   NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
*   DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
*   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*
**********************************************************************************************/

#ifndef PNTR_PEANUTGB_H_
#define PNTR_PEANUTGB_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PNTR_PEANUTGB_API
    #define PNTR_PEANUTGB_API PNTR_API
#endif

struct gb_s;

/**
 * Loads a game from the given fileName.
 */
PNTR_PEANUTGB_API struct gb_s* pntr_load_peanutgb(const char* fileName);

/**
 * Loads a game from the given ROM data. Takes ownership of the data, even when loading fails.
 *
 * @param data The rom data.
 * @param size The size of the rom data, in bytes.
 */
PNTR_PEANUTGB_API struct gb_s* pntr_load_peanutgb_from_memory(void* data, unsigned int size);
PNTR_PEANUTGB_API void pntr_unload_peanutgb(struct gb_s* gb);

/**
 * Run an update of peanutgb. This is expected to be called 60 times a second.
 */
PNTR_PEANUTGB_API bool pntr_update_peanutgb(struct gb_s* gb);
PNTR_PEANUTGB_API int pntr_peanutgb_width();
PNTR_PEANUTGB_API int pntr_peanutgb_height();
PNTR_PEANUTGB_API void pntr_draw_peanutgb(pntr_image* dst, struct gb_s* gb, int posX, int posY);
PNTR_PEANUTGB_API void pntr_draw_peanutgb_scaled(pntr_image* dst, struct gb_s* gb, int posX, int posY, float scaleX, float scaleY, float offsetX, float offsetY, pntr_filter filter);
PNTR_PEANUTGB_API void pntr_peanutgb_set_palette(struct gb_s* gb, pntr_color col1, pntr_color col2, pntr_color col3, pntr_color col4);
PNTR_PEANUTGB_API pntr_image* pntr_peanutgb_image(struct gb_s* gb);

/**
 * Gets the cartridge's battery-backed save RAM. The data remains owned by the emulator.
 *
 * @param size Where to store the size of the save data, in bytes.
 *
 * @return The save data, or NULL if the cartridge has no save RAM.
 */
PNTR_PEANUTGB_API void* pntr_peanutgb_save_data(struct gb_s* gb, unsigned int* size);

/**
 * Loads battery-backed save RAM, like from pntr_peanutgb_save_data(). Does not take ownership of the data.
 */
PNTR_PEANUTGB_API bool pntr_peanutgb_load_save_data(struct gb_s* gb, const void* data, unsigned int size);

/**
 * Saves the cartridge's battery-backed save RAM to the given file, like a .sav file.
 */
PNTR_PEANUTGB_API bool pntr_peanutgb_save_file(struct gb_s* gb, const char* fileName);

/**
 * Loads the cartridge's battery-backed save RAM from the given file, like a .sav file.
 */
PNTR_PEANUTGB_API bool pntr_peanutgb_load_save_file(struct gb_s* gb, const char* fileName);

#ifdef PNTR_APP_API
PNTR_PEANUTGB_API void pntr_peanutgb_event(struct gb_s* gb, pntr_app_event* event);
#endif

#ifdef __cplusplus
}
#endif

#endif  // PNTR_PEANUTGB_H_

#ifdef PNTR_PEANUTGB_IMPLEMENTATION
#ifndef PNTR_PEANUTGB_IMPLEMENTATION_ONCE
#define PNTR_PEANUTGB_IMPLEMENTATION_ONCE

// Peanut-GB Configuration
#define ENABLE_LCD 1

#ifndef PNTR_PEANUTGB_PEANUT_GB_H
#define PNTR_PEANUTGB_PEANUT_GB_H "Peanut-GB/peanut_gb.h"
#endif
#include PNTR_PEANUTGB_PEANUT_GB_H

#include <setjmp.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pntr_peanutgb_priv {
	/* Pointer to allocated memory holding GB file. */
	uint8_t *rom;
	size_t romSize;

	/* Pointer to allocated memory holding save file. */
	uint8_t *cart_ram;
	size_t cartRamSize;

	/* Frame buffer */
	pntr_image* fb;
    bool hasError;

    /* Where to return to when Peanut-GB reports an error. */
    jmp_buf errorJump;

    pntr_color palette[4];
} pntr_peanutgb_priv;

PNTR_PEANUTGB_API void pntr_peanutgb_set_palette(struct gb_s* gb, pntr_color col1, pntr_color col2, pntr_color col3, pntr_color col4) {
    if (gb == NULL) {
        return;
    }

	pntr_peanutgb_priv* priv = gb->direct.priv;
    if (priv == NULL) {
        return;
    }

    priv->palette[0] = col1;
    priv->palette[1] = col2;
    priv->palette[2] = col3;
    priv->palette[3] = col4;
}

/**
 * Returns a byte from the ROM file at the given address.
 */
uint8_t pntr_peanutgb_rom_read(struct gb_s *gb, const uint_fast32_t addr) {
	const pntr_peanutgb_priv* const p = gb->direct.priv;
	if (addr >= p->romSize) {
		return 0xFF;
	}
	return p->rom[addr];
}

/**
 * Returns a byte from the cartridge RAM at the given address.
 */
uint8_t pntr_peanutgb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr) {
	const pntr_peanutgb_priv* const p = gb->direct.priv;
	if (addr >= p->cartRamSize) {
		return 0xFF;
	}
	return p->cart_ram[addr];
}

/**
 * Writes a given byte to the cartridge RAM at the given address.
 */
void pntr_peanutgb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t val) {
	const pntr_peanutgb_priv* const p = gb->direct.priv;
	if (addr >= p->cartRamSize) {
		return;
	}
	p->cart_ram[addr] = val;
}

/**
 * Records the error and jumps back out of gb_run_frame(), as Peanut-GB expects this to never return.
 */
void pntr_peanutgb_error(struct gb_s *gb, const enum gb_error_e gb_err, const uint16_t val) {
	pntr_peanutgb_priv* priv = gb->direct.priv;
    priv->hasError = true;

    (void)val;

    #ifdef PNTR_APP_API
	const char* gb_err_str[GB_INVALID_MAX] = {
		"pntr_peanutgb: Unknown error",
		"pntr_peanutgb: Invalid opcode",
		"pntr_peanutgb: Invalid read",
		"pntr_peanutgb: Invalid write",
		"pntr_peanutgb: Halt forever"
	};

	pntr_app_log(PNTR_APP_LOG_ERROR, gb_err < GB_INVALID_MAX ? gb_err_str[gb_err] : gb_err_str[GB_UNKNOWN_ERROR]);
    #else
    (void)gb_err;
    #endif

    longjmp(priv->errorJump, 1);
}

#ifdef ENABLE_LCD
/**
 * Draws scanline into framebuffer.
 */
void pntr_peanutgb_lcd_draw_line(struct gb_s *gb, const uint8_t *pixels, const uint_fast8_t line) {
	pntr_peanutgb_priv* priv = gb->direct.priv;

    int posY = line;
	for(unsigned int x = 0; x < LCD_WIDTH; x++) {
        pntr_color color = priv->palette[pixels[x] & 3];
        pntr_draw_point_unsafe(priv->fb, x, posY, color);
    }
}
#endif

PNTR_PEANUTGB_API struct gb_s* pntr_load_peanutgb(const char* fileName) {
    unsigned int bytesRead = 0;
    void* data = pntr_load_file(fileName, &bytesRead);
    return pntr_load_peanutgb_from_memory(data, bytesRead);
}

PNTR_PEANUTGB_API struct gb_s* pntr_load_peanutgb_from_memory(void* data, unsigned int size) {
    if (data == NULL) {
        return NULL;
    }

    // The cartridge header ends at 0x014F.
    if (size < 0x150) {
        pntr_unload_memory(data);
        return NULL;
    }

    struct gb_s* gb = pntr_load_memory(sizeof(struct gb_s));
    if (gb == NULL) {
        pntr_unload_memory(data);
        return NULL;
    }

    pntr_peanutgb_priv* priv = pntr_load_memory(sizeof(pntr_peanutgb_priv));
    if (priv == NULL) {
        pntr_unload_memory(gb);
        pntr_unload_memory(data);
        return NULL;
    }

    priv->rom = (uint8_t*)data;
    priv->romSize = size;
    priv->cart_ram = NULL;
    priv->cartRamSize = 0;
    priv->hasError = false;
    priv->fb = pntr_new_image(pntr_peanutgb_width(), pntr_peanutgb_height());
    if (priv->fb == NULL) {
        pntr_unload_memory(priv);
        pntr_unload_memory(gb);
        pntr_unload_memory(data);
        return NULL;
    }

    enum gb_init_error_e ret = gb_init(gb,
            &pntr_peanutgb_rom_read,
            &pntr_peanutgb_cart_ram_read,
			&pntr_peanutgb_cart_ram_write,
			&pntr_peanutgb_error,
			priv);

	if(ret != GB_INIT_NO_ERROR) {
        pntr_unload_peanutgb(gb);
		return NULL;
	}

    // https://lospec.com/palette-list/nintendo-gameboy-bgb
    pntr_peanutgb_set_palette(gb,
        pntr_get_color(0xe0f8d0FF),
        pntr_get_color(0x88c070FF),
        pntr_get_color(0x346856FF),
        pntr_get_color(0x081820FF)
    );

    size_t saveSize = 0;
    if (gb_get_save_size_s(gb, &saveSize) == 0 && saveSize > 0) {
        priv->cart_ram = pntr_load_memory(saveSize);
        if (priv->cart_ram == NULL) {
            pntr_unload_peanutgb(gb);
            return NULL;
        }
        memset(priv->cart_ram, 0, saveSize);
        priv->cartRamSize = saveSize;
    }

    #ifdef ENABLE_LCD
    gb_init_lcd(gb, pntr_peanutgb_lcd_draw_line);
    #endif

    return gb;
}

PNTR_PEANUTGB_API void pntr_draw_peanutgb(pntr_image* dst, struct gb_s* gb, int posX, int posY) {
    pntr_draw_image(dst, pntr_peanutgb_image(gb), posX, posY);
}

PNTR_PEANUTGB_API pntr_image* pntr_peanutgb_image(struct gb_s* gb) {
    if (gb == NULL) {
        return NULL;
    }

    pntr_peanutgb_priv* priv = (pntr_peanutgb_priv*)gb->direct.priv;
    return priv->fb;
}

PNTR_PEANUTGB_API void pntr_draw_peanutgb_scaled(pntr_image* dst, struct gb_s* gb, int posX, int posY, float scaleX, float scaleY, float offsetX, float offsetY, pntr_filter filter) {
    pntr_draw_image_scaled(dst, pntr_peanutgb_image(gb), posX, posY, scaleX, scaleY, offsetX, offsetY, filter, PNTR_WHITE);
}

PNTR_PEANUTGB_API bool pntr_update_peanutgb(struct gb_s* gb) {
    if (gb == NULL) {
        return false;
    }

    /* Execute CPU cycles until the screen has to be redrawn. */
    pntr_peanutgb_priv* priv = gb->direct.priv;

    if (priv->hasError) {
        return false;
    }

    if (setjmp(priv->errorJump) == 0) {
        gb_run_frame(gb);
    }

    if (priv->hasError) {
        return false;
    }

    return true;
}

PNTR_PEANUTGB_API void* pntr_peanutgb_save_data(struct gb_s* gb, unsigned int* size) {
    if (size != NULL) {
        *size = 0;
    }

    if (gb == NULL) {
        return NULL;
    }

    pntr_peanutgb_priv* priv = gb->direct.priv;
    if (priv->cart_ram == NULL || priv->cartRamSize == 0) {
        return NULL;
    }

    if (size != NULL) {
        *size = (unsigned int)priv->cartRamSize;
    }

    return priv->cart_ram;
}

PNTR_PEANUTGB_API bool pntr_peanutgb_load_save_data(struct gb_s* gb, const void* data, unsigned int size) {
    if (gb == NULL || data == NULL || size == 0) {
        return false;
    }

    pntr_peanutgb_priv* priv = gb->direct.priv;
    if (priv->cart_ram == NULL || priv->cartRamSize == 0) {
        return false;
    }

    // Some emulators append extra data, like the RTC, so only copy what fits.
    memcpy(priv->cart_ram, data, size < priv->cartRamSize ? size : priv->cartRamSize);

    return true;
}

PNTR_PEANUTGB_API bool pntr_peanutgb_save_file(struct gb_s* gb, const char* fileName) {
    unsigned int size;
    void* data = pntr_peanutgb_save_data(gb, &size);
    if (data == NULL || fileName == NULL) {
        return false;
    }

    return pntr_save_file(fileName, data, size);
}

PNTR_PEANUTGB_API bool pntr_peanutgb_load_save_file(struct gb_s* gb, const char* fileName) {
    if (gb == NULL || fileName == NULL || pntr_peanutgb_save_data(gb, NULL) == NULL) {
        return false;
    }

    unsigned int size = 0;
    void* data = pntr_load_file(fileName, &size);
    if (data == NULL) {
        return false;
    }

    bool result = pntr_peanutgb_load_save_data(gb, data, size);
    pntr_unload_file(data);

    return result;
}

PNTR_PEANUTGB_API void pntr_unload_peanutgb(struct gb_s* gb) {
    if (gb == NULL) {
        return;
    }

    pntr_peanutgb_priv* priv = gb->direct.priv;
    if (priv != NULL) {
        pntr_unload_memory(priv->cart_ram);
        pntr_unload_memory(priv->rom);
        pntr_unload_image(priv->fb);
        pntr_unload_memory(priv);
    }

    pntr_unload_memory(gb);
}

#ifdef PNTR_APP_API
/**
 * Restarts the game, clearing any previous error.
 */
static void pntr_peanutgb_reset(struct gb_s* gb) {
    pntr_peanutgb_priv* priv = gb->direct.priv;
    priv->hasError = false;
    gb_reset(gb);
}

PNTR_PEANUTGB_API void pntr_peanutgb_event(struct gb_s* gb, pntr_app_event* event) {
    if (gb == NULL || event == NULL) {
        return;
    }

    switch (event->type) {
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP:
            switch(event->gamepadButton) {
                case PNTR_APP_GAMEPAD_BUTTON_B:
                case PNTR_APP_GAMEPAD_BUTTON_X:
                    gb->direct.joypad_bits.a = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_Y:
                case PNTR_APP_GAMEPAD_BUTTON_A:
                    gb->direct.joypad_bits.b = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_SELECT:
                    gb->direct.joypad_bits.select = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_START:
                    gb->direct.joypad_bits.start = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_UP:
                    gb->direct.joypad_bits.up = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_RIGHT:
                    gb->direct.joypad_bits.right = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_DOWN:
                    gb->direct.joypad_bits.down = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_LEFT:
                    gb->direct.joypad_bits.left = event->type != PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_MENU:
                    if (event->type == PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP) {
                        pntr_peanutgb_reset(gb);
                    }
                    break;
                case PNTR_APP_GAMEPAD_BUTTON_UNKNOWN:
                default:
                    // Nothing.
                    break;
            }
        break;

        case PNTR_APP_EVENTTYPE_KEY_DOWN:
        case PNTR_APP_EVENTTYPE_KEY_UP:
            switch(event->key) {
                case PNTR_APP_KEY_X:
                case PNTR_APP_KEY_A:
                    gb->direct.joypad_bits.a = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_Z:
                case PNTR_APP_KEY_S:
                    gb->direct.joypad_bits.b = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_RIGHT_SHIFT:
                case PNTR_APP_KEY_BACKSPACE:
                case PNTR_APP_KEY_LEFT_SHIFT:
                    gb->direct.joypad_bits.select = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_ENTER:
                    gb->direct.joypad_bits.start = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_UP:
                    gb->direct.joypad_bits.up = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_RIGHT:
                    gb->direct.joypad_bits.right = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_DOWN:
                    gb->direct.joypad_bits.down = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_LEFT:
                    gb->direct.joypad_bits.left = event->type != PNTR_APP_EVENTTYPE_KEY_DOWN;
                    break;
                case PNTR_APP_KEY_R:
                    if (event->type == PNTR_APP_EVENTTYPE_KEY_UP) {
                        pntr_peanutgb_reset(gb);
                    }
                    break;
                default:
                    // Ignore all other cases.
                    break;
            }
        break;
        default:
            // Ignore all other events.
            break;
    }
}
#endif

PNTR_PEANUTGB_API int pntr_peanutgb_width() {
    return LCD_WIDTH;
}

PNTR_PEANUTGB_API int pntr_peanutgb_height() {
    return LCD_HEIGHT;
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_PEANUTGB_IMPLEMENTATION_ONCE
#endif  // PNTR_PEANUTGB_IMPLEMENTATION
