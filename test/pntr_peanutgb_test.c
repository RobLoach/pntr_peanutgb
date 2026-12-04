// Always enable assert(), as the tests run code inside of them.
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_PEANUTGB_IMPLEMENTATION
#include "../pntr_peanutgb.h"

/**
 * Builds a ROM of the given size that runs the given program from the entry point.
 */
static uint8_t* make_rom(unsigned int romSize, const uint8_t* program, size_t programSize, uint8_t cartType, uint8_t ramSize) {
    uint8_t* rom = pntr_load_memory(romSize);
    assert(rom != NULL);
    memset(rom, 0, romSize);
    memcpy(rom + 0x100, program, programSize);
    rom[0x147] = cartType;
    rom[0x149] = ramSize;

    // Header checksum
    uint8_t checksum = 0;
    for (int i = 0x134; i <= 0x14C; i++) {
        checksum = checksum - rom[i] - 1;
    }
    rom[0x14D] = checksum;

    return rom;
}

static const uint8_t loop[] = {0x18, 0xFE}; // JR -2
static const uint8_t invalidOpcode[] = {0xD3};
static const uint8_t readBank1[] = {0xFA, 0x00, 0x40, 0x18, 0xFE}; // LD A,(0x4000); JR -2
static const uint8_t writeCartRam[] = {
    0x3E, 0x0A, 0xEA, 0x00, 0x00, // Enable cart RAM
    0x3E, 0x42, 0xEA, 0x00, 0xA0, // Write 0x42 to 0xA000
    0x18, 0xFE
};

int main(void) {
    struct gb_s* gb;

    // Running
    gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, loop, sizeof(loop), 0x00, 0x00), 0x8000);
    assert(gb != NULL);
    assert(pntr_update_peanutgb(gb));
    assert(pntr_peanutgb_image(gb) != NULL);
    assert(pntr_peanutgb_save_data(gb, NULL) == NULL);
    pntr_unload_peanutgb(gb);

    // Runtime errors stop the emulator
    gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, invalidOpcode, sizeof(invalidOpcode), 0x00, 0x00), 0x8000);
    assert(gb != NULL);
    assert(!pntr_update_peanutgb(gb));
    assert(!pntr_update_peanutgb(gb));
    pntr_unload_peanutgb(gb);

    // Truncated ROMs are rejected
    uint8_t* tiny = pntr_load_memory(0x100);
    memset(tiny, 0, 0x100);
    assert(pntr_load_peanutgb_from_memory(tiny, 0x100) == NULL);
    assert(pntr_load_peanutgb_from_memory(NULL, 0) == NULL);

    // Reads past the end of a short ROM stay in bounds
    gb = pntr_load_peanutgb_from_memory(make_rom(0x4000, readBank1, sizeof(readBank1), 0x00, 0x00), 0x4000);
    assert(gb != NULL);
    assert(pntr_update_peanutgb(gb));
    pntr_unload_peanutgb(gb);

    // Battery saves
    const char* saveFile = "pntr_peanutgb_test.sav";
    remove(saveFile);
    unsigned int size = 0;
    gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, writeCartRam, sizeof(writeCartRam), 0x03, 0x02), 0x8000);
    assert(gb != NULL);
    assert(pntr_update_peanutgb(gb));
    uint8_t* saveData = pntr_peanutgb_save_data(gb, &size);
    assert(saveData != NULL);
    assert(size == 0x2000);
    assert(saveData[0] == 0x42);
    assert(pntr_peanutgb_save_file(gb, saveFile));
    pntr_unload_peanutgb(gb);

    gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, loop, sizeof(loop), 0x03, 0x02), 0x8000);
    assert(gb != NULL);
    saveData = pntr_peanutgb_save_data(gb, &size);
    assert(saveData[0] == 0x00);
    assert(pntr_peanutgb_load_save_file(gb, saveFile));
    assert(saveData[0] == 0x42);
    assert(!pntr_peanutgb_load_save_file(gb, "pntr_peanutgb_missing.sav"));
    pntr_unload_peanutgb(gb);
    remove(saveFile);

    printf("pntr_peanutgb_test: Passed\n");
    return 0;
}
