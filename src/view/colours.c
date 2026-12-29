/* Written by tools/art/sprites.py. */
#include <stdint.h>
#include "view/view.h"

/* The group of the sprite palette for each picture of 24 x 24. */
const uint8_t sprite_group[39] = {
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 13, 13, 13, 12, 12, 12, 0, 0, 0, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 15, 15, 15, 15, 15, 15
};

/* The headline of the title. Red, green and the high bits of blue, then its low bit. */
const uint16_t title_cycle[8] = { 0x0E0, 0x0F0, 0x0FC, 0x01C, 0x11F, 0x107, 0x1E3, 0x000 };

/* The other houses: the palette index for each of the first 12. */
const uint8_t schemes[3][SCHEMES] = {
    { 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 },
    { 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35 },
    { 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47 }
};
