/* The full screens: the title, the report of a day, and the high scores. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "dma/dma.h"
#include "palette/palette.h"
#include "rules/rules.h"
#include "view/view.h"

/* Texts of the original. */
#define A_PAPERBOY 0xD0AD       /* .. of the month */
#define A_MENU     0xD131
#define A_CONTROLS 0xD147       /* 4 of 9 characters */
#define A_REPORT   0xD5A5
#define A_DAYS     0xD5F7
#define A_CANCEL   0xD5B5
#define A_PERFECT  0xD5CF
#define A_NEW      0xD5E2
#define A_SCORES   0xE531
#define A_SPACE    0xE549
#define A_INITIALS 0xE650
#define A_TABLE    0xE668       /* 10 records of 9, the lowest first */
#define CH_0    0x3B
#define C_DOT      0x49
#define C_250      0x93         /* two characters */
#define C_500      0x95

/* The colours of the full screens are those of the panel, except the title's. */
#define TITLE_COLOURS 0x04

static void full(void)
{
    in_street = 0;
    draw_hidden();
    sprites_none();
}

/* The buffer shows, and changes go on it. */
static void show_and_draw(void)
{
    uint8_t shown_page = hidden_page;

    flip();
    hidden_page = shown_page;
}

static void wait_frame(void)
{
    uint8_t f = frames;

    while (frames == f)
        ;
    seen = frames;
}

static void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t v)
{
    for (; h; --h, ++y)
        sp_dma_fill(screen_row(y) + x, w, v);
}

/* --- the title -------------------------------------------------------------*/

#define TITLE_FRAMES 800        /* 240 times 234000 T-states */

static void controls_draw(void)
{
    uint8_t n, *to;

    for (n = 184; n != 192; ++n) {
        to = screen_row(n) + 184;
        ZXN_WRITE_MMU1(PAGE_TITLE + (n >> 5));
        sp_dma_copy(to + WIN_FROM, to, 72);
    }
    text(184, 184, A_CONTROLS + 9 * controls, TITLE_INK);
}

void title_run(uint8_t *start)
{
    uint8_t n, down, was = 0, turn = 0;
    uint16_t left;

    full();
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU0(hidden_page + n);
        ZXN_WRITE_MMU1(PAGE_TITLE + n);
        sp_dma_copy(AT(WIN_FROM), AT(WIN_TO), 0x2000);
    }
    /* the name of the first in the table, and his title */
    for (n = 0; n != 3; ++n) {
        letter(8 + (n << 4), 8, peek(A_TABLE + 9 * 9 + n), TITLE_INK);
        letter(16 + (n << 4), 8, C_DOT, TITLE_INK);
    }
    text(64, 8, A_PAPERBOY, TITLE_INK);
    text(8, 184, A_MENU, TITLE_INK);
    controls_draw();
    show_and_draw();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, TITLE_COLOURS);
    *start = 0;
    for (left = TITLE_FRAMES; left; --left) {
        wait_frame();
        if (!(left & 3)) {
            /* the headline takes the next colour */
            sp_pal_9bit_set(RPC_SELECT_LAYER_2_PALETTE_1, TITLE_CYCLE, title_cycle[turn >> 1 & 7]);
            ++turn;
        }
        down = (uint8_t)~z80_inp(0xF7FE) & 0x01;
        if (down && !was) {
            controls = (controls + 1) & 3;
            controls_draw();
        }
        was = down;
        if (!(z80_inp(0xEFFE) & 0x01)) {
            *start = 1;
            break;
        }
        if (!(z80_inp(0x7FFE) & 0x01))
            break;
    }
}

/* Lines close over the screen, 8 steps. */
void wipe(void)
{
    uint8_t step, y, k;

    full();
    hidden_page = buffer_no ? PAGE_L2_A : PAGE_L2_B;       /* the one that shows */
    for (step = 0; step != 8; ++step) {
        for (y = step; y < 192; y += 8)
            sp_dma_fill(screen_row(y), 256, COLOUR_BLACK);
        for (k = 4; k; --k)
            wait_frame();
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
}

/* --- the report of a day ---------------------------------------------------*/

/* The street goes up to the right, in two parts of ten houses. */
static uint8_t house_x(uint8_t n)
{
    if (n > 9)
        n += 2;
    return (4 + n) << 3;
}

static uint8_t house_y(uint8_t n)
{
    if (n > 9)
        n += 2;
    return (22 - n) << 3;
}

static uint8_t grass(uint8_t x, uint8_t y)
{
    uint8_t v = x * 5 ^ y * 11;

    return (v & 0x1F) == 3 ? COLOUR_GRASS2 : COLOUR_GRASS;
}

static void house_draw(uint8_t n, uint8_t lit)
{
    uint8_t x = house_x(n), y = house_y(n), r, k, *p;
    uint8_t roof = lit ? COLOUR_ROOF_LIT : COLOUR_ROOF_DARK, wall = lit ? COLOUR_HOUSE_LIT : COLOUR_HOUSE_DARK;

    /* 9 x 8 pixels: a roof, and a wall with a door */
    for (r = 0; r != 8; ++r) {
        p = screen_row(y + r) + x;
        for (k = 0; k != 8; ++k)
            if (r < 4) {
                if (k + r >= 3 && k < 5 + r)
                    p[k] = roof;
            } else if (k && k != 7)
                p[k] = k > 2 && k < 5 && r > 5 ? COLOUR_BLACK : wall;
    }
}

void results_draw(void)
{
    uint8_t x, y, n, *p;

    full();
    for (y = 0; y != 192; ++y) {
        p = screen_row(y);
        if (y < 7 || y > 184 || (y > 88 && y < 103)) {
            sp_dma_fill(p, 256, COLOUR_ROAD);
            continue;
        }
        if (y == 7 || y == 184 || y == 88 || y == 103)
            sp_dma_fill(p, 256, COLOUR_KERB);
        else {
            /* the grass is the same again after 32 pixels */
            for (x = 0; x != 32; ++x)
                p[x] = grass(x, y);
            sp_dma_copy(p, p + 32, 224);
        }
        /* the street and its edges: x + y is the same along it */
        p += 220 - y;
        p[0] = p[1] = p[16] = p[17] = COLOUR_KERB;
        for (n = 2; n != 16; ++n)
            p[n] = COLOUR_ROAD;
    }
    text_tall(0, 8, A_REPORT, RAMP_LABEL);
    text_tall(120, 8, A_DAYS + 10 * (uint16_t)day, RAMP_LABEL);
    digits_draw(64, 32, score, RAMP_DIGIT);
    for (n = 0; n != HOUSES; ++n)
        house_draw(n, houses[n] & HOUSE_WAS);
    show_and_draw();
}

/* The place beside a house, and what stood there goes. */
static void beside(uint8_t n)
{
    uint8_t x = house_x(n) + 8, y = house_y(n), r, k, *p;

    for (r = 8; r; --r, ++y) {
        p = screen_row(y);
        for (k = 0; k != 16; ++k) {
            uint8_t side = x + k + y;
            uint8_t on = side > 219 && side < 238;
            p[(uint8_t)(x + k)] = on ? side < 222 || side > 235 ? COLOUR_KERB : COLOUR_ROAD : grass(x + k, y);
        }
    }
}

void results_do(uint8_t what, uint8_t n)
{
    uint8_t x = house_x(n), y = house_y(n), k;

    switch (what) {
    case MARK_LOST:
        house_draw(n, 0);
        break;
    case MARK_NEW:
        house_draw(n, 1);
        break;
    case MARK_250:
    case MARK_500:
        k = what == MARK_250 ? C_250 : C_500;
        beside(n);
        letter(x + 8, y, k, RAMP_TEXT);
        letter(x + 16, y, k + 1, RAMP_TEXT);
        break;
    case MARK_PAID:
        beside(n);
        hiss(2500);
        rest(545);
        box(64, 32, 48, 8, COLOUR_GRASS);
        digits_draw(64, 32, score, RAMP_DIGIT);
    }
}

void results_say(uint8_t what)
{
    if (what == TEXT_NEW)
        text_tall(112, 136, A_NEW, RAMP_LABEL);
    else
        text_tall(80, 168, what == TEXT_PERFECT ? A_PERFECT : A_CANCEL, RAMP_LABEL);
}

/* --- the high scores -------------------------------------------------------*/

#define SCORES_X 80
#define NAME_X 96

static uint8_t score_y(uint8_t place)
{
    return 24 + (place << 4);
}

static void score_line(uint8_t place)
{
    uint16_t a = A_TABLE + 9 * (uint16_t)(9 - place);
    uint8_t y = score_y(place), n;

    if (place == 9) {
        letter(SCORES_X - 8, y, CH_0 + 1, RAMP_TEXT);
        letter(SCORES_X, y, CH_0, RAMP_TEXT);
    } else
        letter(SCORES_X, y, CH_0 + 1 + place, RAMP_TEXT);
    letter(SCORES_X + 8, y, C_DOT, RAMP_TEXT);
    for (n = 0; n != 3; ++n)
        letter(NAME_X + (n << 3), y, peek(a + n), RAMP_TEXT);
    for (n = 0; n != 6; ++n)
        letter(128 + (n << 3), y, CH_0 + peek(a + 3 + n), RAMP_DIGIT);
}

static void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t n, *p;

    sp_dma_fill(screen_row(y) + x, w, COLOUR_FRAME);
    sp_dma_fill(screen_row(y + 1) + x, w, COLOUR_FRAME);
    sp_dma_fill(screen_row(y + h - 2) + x, w, COLOUR_FRAME);
    sp_dma_fill(screen_row(y + h - 1) + x, w, COLOUR_FRAME);
    for (n = y; n != (uint8_t)(y + h); ++n) {
        p = screen_row(n) + x;
        p[0] = p[1] = p[w - 1] = p[w - 2] = COLOUR_FRAME;
    }
}

/* The name of a new score: up and down for the letter, fire for the next one. */
static void name_get(uint8_t place)
{
    uint16_t a = A_TABLE + 9 * (uint16_t)(9 - place);
    uint8_t n, c, k, y = score_y(place), wait;

    box(NAME_X, y, 24, 8, COLOUR_BOX);
    for (n = 0; n != 3; ++n) {
        c = 0x21;
        for (;;) {
            box(NAME_X + (n << 3), y, 8, 8, COLOUR_BOX);
            letter(NAME_X + (n << 3), y, c, RAMP_LABEL);
            for (wait = 9; wait; --wait)
                wait_frame();
            k = keys();
            if (k & KEY_FIRE)
                break;
            if (k == KEY_UP)
                c = c == 0x3A ? 0x20 : c == 0x20 ? 0x21 : c + 1;
            else if (k == KEY_DOWN)
                c = c == 0x20 ? 0x3A : c - 1;
        }
        poke(a + n, c);
        while (keys() & KEY_FIRE)
            wait_frame();
    }
}

void scores_draw(uint8_t place)
{
    uint8_t n;

    full();
    screen_fill(COLOUR_NIGHT);
    frame(3, 3, 250, 186);
    box(68, 18, 120, 163, COLOUR_BOX);
    frame(68, 18, 120, 163);
    text(88, 8, A_SCORES, RAMP_LABEL);
    for (n = 0; n != 10; ++n)
        score_line(n);
    show_and_draw();
    if (place != 10) {
        box(80, 184, 104, 8, COLOUR_NIGHT);
        text(80, 184, A_INITIALS, RAMP_LABEL);
        /* fire can still be down from the game */
        tune(0x73DB);
        name_get(place);
    }
    box(80, 184, 104, 8, COLOUR_NIGHT);
    text(80, 184, A_SPACE, RAMP_LABEL);
}

void scores_hold(void)
{
    sprites_logo(1);
    while (z80_inp(0x7FFE) & 0x01)
        wait_frame();
    sprites_logo(0);
}
