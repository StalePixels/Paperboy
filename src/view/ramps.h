/* Written by tools/art/sprites.py: the palette indexes that the program uses. */
#ifndef RAMPS_H
#define RAMPS_H

#define RAMP_LABEL         0x70
#define RAMP_DIGIT         0x80
#define RAMP_LIFE          0x88
#define RAMP_PAPER         0x90
#define RAMP_TICKER        0xA0
#define RAMP_TEXT          0xB0
#define COLOUR_BLACK       0x30
#define COLOUR_WHITE       0x53
#define COLOUR_GRASS       0x3A
#define COLOUR_GRASS2      0x3C
#define COLOUR_ROAD        0x32
#define COLOUR_KERB        0x37
#define COLOUR_NIGHT       0xE4
#define COLOUR_BOX         0xE5
#define COLOUR_FRAME       0x37
#define COLOUR_ROOF_LIT    0x5D
#define COLOUR_ROOF_DARK   0x33
#define COLOUR_HOUSE_LIT   0x0B
#define COLOUR_HOUSE_DARK  0x31

/* The first indexes are the colours of a house. */
#define SCHEMES            12

/* The title has its own palette. */
#define TITLE_INK          2
#define TITLE_CYCLE        1

/* The picture in the border: a group whose colours 8 to 15 are those of the ZX Spectrum. */
#define LOGO_GROUP         2
#define LOGO_FIRST         8

#endif
