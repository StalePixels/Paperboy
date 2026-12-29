/* Main memory: from the end of the start-up to the start of the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>

#include "file/file.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "rules/addresses.h"
#include "game/machine.h"
#include "game/pages.h"
#include "spooge.h"

uint8_t noise_runs[256], noise_first;

/* The title and the panel are packed in the original. data/screens.bin has their
 * masks, 256 x 192 bytes each, before the data of SPO/OGE in the NEX. */
#define SCREEN_SIZE 0xC000UL
#define SCREENS_SIZE (2 * SCREEN_SIZE)
#define A_PANEL 0x8000
#define A_TITLE 0xD63C

/* A 0 comes with the number of zeros after it. To PAGE_UNPACK, in MMU7. */
static void unpack(uint16_t from)
{
    uint8_t *to = AT(0xE000), *end = AT(0xF800);
    uint8_t v, n;

    ZXN_WRITE_MMU7(PAGE_UNPACK);
    while (to != end) {
        /* sp_peek would take MMU7 */
        ZXN_WRITE_MMU6(ORIG_PAGE(from));
        v = *AT(0xC000 | (from++ & 0x1FFF));
        *to++ = v;
        if (v || to == end)
            continue;
        ZXN_WRITE_MMU6(ORIG_PAGE(from));
        for (n = *AT(0xC000 | (from++ & 0x1FFF)); n && to != end; --n)
            *to++ = 0;
    }
}

/* The mask from the NEX, then the original's pixels over it, in 6 pages. */
static void screen_load(uint8_t page, uint32_t mask, uint16_t packed)
{
    uint8_t n, y, x, bits, *p;
    const uint8_t *line;

    unpack(packed);
    sp_nex_data_seek(mask - SCREENS_SIZE);
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU3(page + n);
        sp_nex_data_read(AT(0x6000), 0x2000);
    }
    for (y = 0; y != 192; ++y) {
        ZXN_WRITE_MMU3(page + (y >> 5));
        p = AT(0x6000 + ((uint16_t)(y & 0x1F) << 8));
        line = AT(0xE000 + ((uint16_t)((y & 0xC0) | (y & 7) << 3 | (y >> 3 & 7)) << 5));
        for (x = 0; x != 32; ++x)
            for (bits = *line++, n = 8; n; --n, ++p, bits <<= 1)
                if (bits & 0x80)
                    *p = ~*p;
    }
    ZXN_WRITE_MMU3(11);
    ZXN_WRITE_MMU6(0);
    ZXN_WRITE_MMU7(1);
}

/* The original's noise has the bits of its ROM. NextZXOS has that ROM on drive C.
 * Without it they are those of the ROM that is there. */
#define NOISE_BYTES 512

static void rom_load(void)
{
    uint8_t h, v, k = 0;
    uint8_t *to = noise_runs;
    uint16_t n = 0;

    errno = 0;
    h = esx_f_open("C:/machines/next/48.rom", ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (!errno) {
        n = esx_f_read(h, notes, NOISE_BYTES);
        esx_f_close(h);
    }
    if (n != NOISE_BYTES)
        memcpy(notes, AT(0x0100), NOISE_BYTES);
    v = noise_first = notes[0] & 0x10;
    for (n = 0; n != NOISE_BYTES && to != noise_runs + 254; ++n) {
        if ((notes[n] & 0x10) != v) {
            v ^= 0x10;
            *to++ = k;
            k = 0;
        }
        ++k;
    }
    *to++ = k;
    *to = 0;
    noise_prepare();
}

void game_load(void)
{
    uint8_t n;

    load_group(GROUP_STREET);
    screen_load(PAGE_TITLE, 0, A_TITLE);
    screen_load(PAGE_PANEL, SCREEN_SIZE, A_PANEL);
    rom_load();
    load_palette(SET_STREET, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_TITLE, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);

    /* no more file calls: the windows take the place of the ROM */
    for (n = 0; n != HOUSES; ++n)
        houses[n] = peek(A_HOUSES + 2 + 3 * n);
    view(V_START, 0);
    machine_on();
}
