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
static const uint8_t playSound[] = {
    0x3E, 0x80, 0xE0, 0x26, // NR52: Sound on
    0x3E, 0x77, 0xE0, 0x24, // NR50: Full volume
    0x3E, 0xFF, 0xE0, 0x25, // NR51: All channels to both sides
    0x3E, 0x80, 0xE0, 0x16, // NR21: 50% duty
    0x3E, 0xF0, 0xE0, 0x17, // NR22: Max volume
    0x3E, 0x00, 0xE0, 0x18, // NR23: Frequency low
    0x3E, 0x87, 0xE0, 0x19, // NR24: Trigger, frequency high
    0x18, 0xFE
};

#ifdef PNTR_PEANUTGB_ENABLE_SOUND
/**
 * Runs a few frames of the given ROM, and returns whether the audio samples vary.
 */
static bool audio_varies(const uint8_t* program, size_t programSize) {
    struct gb_s* gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, program, programSize, 0x00, 0x00), 0x8000);
    assert(gb != NULL);
    for (int i = 0; i < 5; i++) {
        assert(pntr_update_peanutgb(gb));
    }

    int frameCount = 0;
    const int16_t* samples = pntr_peanutgb_audio(gb, &frameCount);
    assert(samples != NULL);
    assert(frameCount == (int)AUDIO_SAMPLES);

    bool varies = false;
    for (int i = 1; i < frameCount * 2; i++) {
        if (samples[i] != samples[0]) {
            varies = true;
        }
    }

    pntr_unload_peanutgb(gb);
    return varies;
}
#endif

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

    // Sound
    #ifdef PNTR_PEANUTGB_ENABLE_SOUND
    assert(sizeof(((pntr_peanutgb_priv*)NULL)->audio) == AUDIO_SAMPLES_TOTAL * sizeof(int16_t));
    assert(pntr_peanutgb_audio_sample_rate() == AUDIO_SAMPLE_RATE);
    int frameCount = -1;
    assert(pntr_peanutgb_audio(NULL, &frameCount) == NULL);
    assert(frameCount == 0);
    assert(audio_varies(playSound, sizeof(playSound)));
    assert(!audio_varies(loop, sizeof(loop)));
    #else
    int frameCount = -1;
    gb = pntr_load_peanutgb_from_memory(make_rom(0x8000, playSound, sizeof(playSound), 0x00, 0x00), 0x8000);
    assert(gb != NULL);
    assert(pntr_update_peanutgb(gb));
    assert(pntr_peanutgb_audio(gb, &frameCount) == NULL);
    assert(frameCount == 0);
    assert(pntr_peanutgb_audio_sample_rate() == 0);
    pntr_unload_peanutgb(gb);
    #endif

    printf("pntr_peanutgb_test: Passed\n");
    return 0;
}
