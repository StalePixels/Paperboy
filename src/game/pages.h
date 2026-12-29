/* The game's 8K pages and 16K banks. src/spooge.h has those of the start-up, and
 * gfx/pictures.json gives out the original's data and the finished pictures:
 *
 * 48 to 53  region `street`: the original's memory from 0x4000. The rules change
 *           the map in it
 * 54 to 60  group `street`: tiles, sprites, marks
 *
 * What is in neither list is free. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16      /* pages 32, 33 */
#define BANK_VIEW       17      /* pages 34, 35 */
#define PAGE_L2_A       18      /* 18 to 23: Layer 2 */
#define PAGE_UNPACK     30      /* a packed screen of the original, only while it loads */
#define PAGE_LINES      61      /* the ticker: 16 lines of 256 pixels */
#define PAGE_TITLE      62      /* 62 to 67: the finished title */
#define PAGE_PANEL      68      /* 68 to 73: the finished panel */
#define PAGE_L2_B       74      /* 74 to 79: the second buffer */
#define PAGE_RING       80      /* 80 to 87: the street, 256 x 256 */
#define PAGE_COLOURS    88      /* 88 to 93: the tiles of the street in 3 more colours */

/* The two places where other pages come in: 8K each, at 0x0000 and 0x2000. The
 * program needs no ROM during the game. */
#define WIN_TO          0x0000
#define WIN_FROM        0x2000

/* The page of an address of the original. */
#define ORIG_PAGE(address) (DATA_STREET + ((uint16_t)((address) - 0x4000) >> 13))

#endif
