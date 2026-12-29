/* The street: a ring of 256 x 256 pixels, and the window on it.
 *
 * `moved` is how far the world has gone to the left and down. A pixel that is x
 * from the left of the window and r above its bottom line is at column
 * moved + x and row ~(moved + r) of the ring. Only the cells that come in are
 * drawn: 23 at the top and the column at the right. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "rules/rules.h"
#include "view/view.h"

static uint8_t moved, moved_was;
static slide_t camera;
static uint8_t course;          /* the set of tiles */

/* For each colour of the street the pages of its two halves, and where the
 * tiles start in them. The halves have the last tile first. */
#define COURSE 4
static uint8_t tile_page[COURSE + 1][2];
static uint16_t tile_at[2], course_at;

#if SCHEMES
extern const uint8_t schemes[3][SCHEMES];

/* The tiles again, in the colours of other houses. */
static void colours_make(void)
{
    uint8_t s, half, v, *to;
    const uint8_t *from, *map;
    uint16_t n;

    for (s = 0; s != 3; ++s)
        for (half = 0; half != 2; ++half) {
            tile_page[s + 1][half] = PAGE_COLOURS + 2 * s + half;
            ZXN_WRITE_MMU0(tile_page[s + 1][half]);
            ZXN_WRITE_MMU1(tile_page[0][half]);
            map = schemes[s];
            from = AT(WIN_FROM + tile_at[half]);
            to = AT(WIN_TO + tile_at[half]);
            for (n = 0x2000; n; --n) {
                v = *from++;
                *to++ = v < SCHEMES ? map[v] : v;
            }
        }
}
#endif

void street_begin(void)
{
    pic_t pic;
    uint8_t n;

    pic_get(PIC_STREET_A, &pic);
    tile_page[0][0] = pic.page;
    tile_at[0] = pic.off;
    pic_get(PIC_STREET_B, &pic);
    tile_page[0][1] = pic.page;
    tile_at[1] = pic.off;
    pic_get(PIC_COURSE_CELLS, &pic);
    tile_page[COURSE][0] = pic.page;
    course_at = pic.off;
    for (n = 1; n != COURSE; ++n) {
        tile_page[n][0] = tile_page[0][0];
        tile_page[n][1] = tile_page[0][1];
    }
#if SCHEMES
    colours_make();
#endif
}

/* --- cells -----------------------------------------------------------------*/

static uint8_t colour;          /* 0 to 3, by the house; COURSE */

/* A cell of the window by its column and its row from the bottom. The street
 * stands on whole cells. */
static void cell(uint8_t column, uint8_t row, uint8_t tile)
{
    uint8_t y = 248 - (uint8_t)(moved + (row << 3));
    uint8_t *to = AT(WIN_TO + ((uint16_t)(y & 0x1F) << 8 | (uint8_t)(moved + (column << 3))));
    uint8_t half = tile >> 7, r, bits, c;

    ZXN_WRITE_MMU0(PAGE_RING + (y >> 5));
    if (colour == COURSE && half) {
        /* the original has no such tile, and shows other bytes of its memory */
        for (r = 7; r != 0xFF; --r) {
            bits = peek(0x5B1E + 8 * (uint16_t)tile + r);
            for (c = 0; c != 8; ++c, bits <<= 1)
                to[c] = bits & 0x80 ? COLOUR_WHITE : COLOUR_BLACK;
            to += 256;
        }
        return;
    }
    ZXN_WRITE_MMU1(tile_page[colour][half]);
    ring_copy(to, AT(WIN_FROM + (colour == COURSE ? course_at : tile_at[half]) + ((uint16_t)(0x7F - (tile & 0x7F)) << 6)));
}

static void strip(void)
{
    uint8_t n;
    uint16_t a = map_at;

    colour = course ? COURSE : houses_gone & 3;
    for (n = 23; n; --n)
        cell(n - 1, 15, peek(a--));
    a = map_at;
    for (n = 14; n != 8; --n) {
        a -= 28;
        cell(22, n, peek(a));
    }
    /* below it is the road */
    for (n = 9; n; --n)
        cell(22, n - 1, 0);
}

static void edge(uint8_t top)
{
    cell(22, top, 0x70);
    cell(22, --top, 0x71);
    while (top)
        cell(22, --top, 0x0C);
}

/* --- pictures that stay in the street --------------------------------------*/

/* A picture of w x w pixels. y as in the rules, for its bottom line. */
static void stamp(uint16_t pic_no, uint8_t x, uint8_t y, uint8_t clip)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *line;
    uint8_t w, r, c, row, v, at;

    pic_get(pic_no, &pic);
    w = (uint8_t)pic.w;
    from = AT(WIN_FROM + pic.off);
    ZXN_WRITE_MMU1(pic.page);
    x += moved;
    y += w - 1;
    for (r = w; r; --r, --y) {
        if (clip && (y < 25 || y >= 0x90)) {
            from += w;
            continue;
        }
        row = ~(moved + y - 24);
        ZXN_WRITE_MMU0(PAGE_RING + (row >> 5));
        line = AT(WIN_TO + ((uint16_t)(row & 0x1F) << 8));
        for (c = w, at = x; c; --c, ++at) {
            v = *from++;
            if (v != PIC_TRANSPARENT)
                line[at] = v;
        }
    }
}

static uint16_t mark_pic(uint16_t sprite)
{
    uint8_t n = (uint8_t)(sprite / SPRITE_BYTES);

    /* 20 to 22 are no pictures */
    return PIC_RIDER_RIGHT + (n < 20 ? n : n - 3);
}

static uint16_t over_pic(uint8_t tile)
{
    switch (tile) {
    case 0xBC: return PIC_OVER_CAN_LEFT;
    case 0xBE: return PIC_OVER_CAN_RIGHT;
    case 0xC0: return PIC_OVER_FLAT;
    case 0xC3: return PIC_OVER_DENT_LEFT;
    case 0xC5: return PIC_OVER_DENT_RIGHT;
    case 0xC7: return PIC_OVER_BATH;
    }
    return PIC_OVER_GLASS;
}

/* --- for the rules ---------------------------------------------------------*/

void street_do(view_t *v)
{
    uint8_t n = (uint8_t)v->n, r;

    switch (v->what) {
    case V_MOVE:
        moved += n;
        break;
    case V_STRIP:
        strip();
        break;
    case V_EDGE:
        edge(n);
        break;
    case V_BLACK:
        while (n)
            cell(22, --n, 0);
        break;
    case V_CLEAR:
        for (n = 0; n != 8; ++n)
            page_fill(PAGE_RING + n, COLOUR_ROAD);
        moved = fine - speed;
        slide_set(&camera, moved);
        moved_was = moved;
        break;
    case V_LOW_CLEAR:
        for (n = 0; n != 48; ++n) {
            r = ~(moved + n);
            ZXN_WRITE_MMU0(PAGE_RING + (r >> 5));
            sp_dma_fill(AT(WIN_TO + ((uint16_t)(r & 0x1F) << 8)), 256, COLOUR_ROAD);
        }
        slide_set(&camera, moved);
        moved_was = moved;
        break;
    case V_TILES:
        course = n;
        break;
    case V_OVERLAY:
        if (v->x < 0xE6)
            stamp(over_pic(n), v->x, v->y, 0);
        break;
    case V_STAMP:
        /* the thing with no picture is hit above the window */
        if (v->y < 0x90)
            stamp(mark_pic(v->n), v->x, v->y, 1);
        break;
    case V_PAPER:
        stamp(PIC_PAPER_TURN0, v->x, v->y, 0);
    }
}

void street_pass(uint8_t n)
{
    uint8_t d = moved - moved_was;

    moved_was = moved;
    if (d > 4)
        slide_set(&camera, moved);      /* there were passes with no picture */
    else
        slide_by(&camera, moved, (int8_t)d, n);
}

void street_make(void)
{
    uint8_t x, from, to = WIN_Y, left = WIN_H, n;

    slide(&camera);
    x = (uint8_t)(camera.at >> 4);
    from = ~(uint8_t)(x + WIN_H - 1);
    run_from_x = x;
    run_to_x = WIN_X;
    n = (uint8_t)-x;                    /* pixels to the end of the raster, 0 for 256 */
    if (!n || n >= WIN_W) {
        run_first = WIN_W;
        run_second = 0;
    } else {
        run_first = n;
        run_second = WIN_W - n;
    }
    run_ready();
    do {
        run_to_y = to & 0x1F;
        run_from_y = from & 0x1F;
        ZXN_WRITE_MMU0(hidden_page + (to >> 5));
        ZXN_WRITE_MMU1(PAGE_RING + (from >> 5));
        n = 32 - (run_to_y > run_from_y ? run_to_y : run_from_y);
        if (n > left)
            n = left;
        run_rows = n;
        run_copy();
        to += n;
        from += n;
        left -= n;
    } while (left);
}
