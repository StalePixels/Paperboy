/* The rider and all that moves, on hardware sprites with 4-bit patterns.
 *
 * A picture of 24 x 24 pixels is four patterns, and an empty one has none. They
 * are in pattern memory from the start, except those of a crash: they use the
 * place of the last ones. */
#include <stdint.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#include "sprite/sprite.h"
#include "rules/rules.h"
#include "view/view.h"

#define PICTURES 39             /* the original's numbers */
#define NO_PATTERN 0xFF
static uint8_t patterns[PICTURES][4];
static uint8_t paper_pattern;   /* 4 of them */
static uint8_t crash_pattern;   /* the first of 4 for the crash */
extern const uint8_t sprite_group[PICTURES];

static slide_t rider_at_x, rider_at_y, paper_at_x[PAPERS], paper_at_y[PAPERS], thing_at_x[THINGS], thing_at_y[THINGS],
    pair_at_x[2], pair_at_y[2];
static uint8_t crash_n, crash_y;        /* the picture of a crash, 0 for none */
static uint8_t things_shown[THINGS];    /* the picture, 0 for none */
static uint8_t rider_shown, papers_shown, turn_shown, pair_shown;

/* --- patterns --------------------------------------------------------------*/

static uint8_t pattern[128];

/* The low 4 bits of the transparent index: no other pixel of a sprite has them. */
#define CLEAR (PIC_TRANSPARENT & 0x0F)

/* A part of a picture of w pixels a row, at x, y in it. 0: it is empty. */
static uint8_t cut(const pic_t *pic, uint8_t x, uint8_t y)
{
    uint8_t w = (uint8_t)pic->w, r, c, v, k, any = 0, *to = pattern;
    const uint8_t *from;

    ZXN_WRITE_MMU1(pic->page);
    for (r = 0; r != 16; ++r) {
        from = AT(WIN_FROM + pic->off + (uint16_t)w * (y + r));
        for (c = 0; c != 16; ++c) {
            v = CLEAR;
            if (y + r < w && x + c < w) {
                k = from[x + c];
                if (k != PIC_TRANSPARENT) {
                    v = k & 0x0F;
                    any = 1;
                }
            }
            if (c & 1)
                *to++ |= v;
            else
                *to = v << 4;
        }
    }
    return any;
}

static uint8_t cut_picture(uint16_t pic_no, uint8_t first, uint8_t *places)
{
    pic_t pic;
    uint8_t k;

    pic_get(pic_no, &pic);
    for (k = 0; k != 4; ++k) {
        places[k] = NO_PATTERN;
        if (cut(&pic, k & 1 ? 16 : 0, k & 2 ? 16 : 0)) {
            sp_spr_4bpp_pattern_upload(first, 1, pattern);
            places[k] = first++;
        }
    }
    return first;
}

/* The picture of a number. 20 to 22 have none. */
static uint16_t pic_of(uint8_t n)
{
    return PIC_RIDER_RIGHT + (n < 20 ? n : n - 3);
}

#define IN_CRASH(n) ((n) == 6 || (n) > 36)
#define ONLY_MARK(n) ((n) == 34 || (n) == 36)

void sprites_start(void)
{
    uint8_t n, p = 0;
    pic_t pic;

    for (n = 0; n != PICTURES; ++n)
        if (!(n > 19 && n < 23) && !IN_CRASH(n) && !ONLY_MARK(n))
            p = cut_picture(pic_of(n), p, patterns[n]);
    paper_pattern = p;
    for (n = 0; n != 4; ++n) {
        pic_get(PIC_PAPER_TURN0 + n, &pic);
        cut(&pic, 0, 0);
        sp_spr_4bpp_pattern_upload(p++, 1, pattern);
    }
    crash_pattern = p;
    sp_spr_hide_all(0, 0);
    sp_spr_clip_set(WIN_X, (uint8_t)(WIN_X + WIN_W - 1), WIN_Y, (uint8_t)(WIN_Y + WIN_H - 1));
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
}

/* --- where they are --------------------------------------------------------*/

static uint8_t number(uint16_t sprite)
{
    return (uint8_t)(sprite / SPRITE_BYTES);
}

#define ZAP 35

/* The rules made a pass. Each thing comes from where it was before it. */
void sprites_pass(uint8_t n)
{
    static uint8_t rider_x_was, rider_y_was;
    uint8_t k;
    int8_t d;
    const paper_t *p = papers;
    const thing_t *t = things;

    crash_n = 0;
    d = rider_x - rider_x_was;
    if (d > 8 || d < -8)
        d = 0;
    slide_by(&rider_at_x, rider_x, d, n);
    d = rider_y - rider_y_was;
    if (d > 2 || d < -14)
        d = 0;
    slide_by(&rider_at_y, rider_y, d, n);
    rider_x_was = rider_x;
    rider_y_was = rider_y;
    rider_shown = number(rider_sprite);

    papers_shown = paper_n;
    turn_shown = paper_turn & 3;        /* the first one of a day has no picture in the original */
    for (k = 0; k != paper_n; ++k, ++p) {
        slide_by(&paper_at_x[k], p->x, -6, n);
        slide_by(&paper_at_y[k], p->y, (int8_t)(p->speed - speed_now), n);
    }
    for (k = 0; k != THINGS; ++k, ++t) {
        if (k >= thing_n || !t->active || t->x >= 0xC7) {
            things_shown[k] = 0;
            continue;
        }
        slide_by(&thing_at_x[k], t->x, things_shown[k] ? (int8_t)(t->x - (uint8_t)(thing_at_x[k].to >> 4)) : 0, n);
        slide_by(&thing_at_y[k], t->y, things_shown[k] ? (int8_t)(t->y - (uint8_t)(thing_at_y[k].to >> 4)) : 0, n);
        things_shown[k] = t->mode >= 2 ? ZAP : number(t->sprite) + (t->mode == 1 && pulse);
    }
    if (!pair.state) {
        pair_shown = 0;
        return;
    }
    {
        uint8_t was = pair_shown;
        const uint8_t *at = &pair.x1;

        pair_shown = number(pair.sprite);
        for (k = 0; k != 2; ++k, at += 2) {
            d = was ? (int8_t)(at[0] - (uint8_t)(pair_at_x[k].to >> 4)) : 0;
            if (d > 8 || d < -8)
                was = d = 0;            /* it starts at the left again */
            slide_by(&pair_at_x[k], at[0], d, n);
            slide_by(&pair_at_y[k], at[1], was ? (int8_t)(at[1] - (uint8_t)(pair_at_y[k].to >> 4)) : 0, n);
        }
    }
}

void sprites_crash(uint16_t sprite, uint8_t y)
{
    uint8_t n = number(sprite);

    if (!n)
        return;                         /* it stays until the next pass */
    cut_picture(pic_of(n), crash_pattern, patterns[n]);
    crash_n = n;
    crash_y = y;
    slide_set(&rider_at_x, rider_x);
}

/* --- the list --------------------------------------------------------------*/

#define LIST 40
static uint8_t list[LIST * 5], *list_at;
static uint8_t listed, listed_was;

static void put(int16_t x, int16_t y, uint8_t p, uint8_t group)
{
    uint8_t *to = list_at;

    if (x <= -16 || x >= WIN_X + WIN_W || y >= 192 || y <= 0)
        return;
    x += 32;
    *to++ = (uint8_t)x;
    *to++ = (uint8_t)(y + 32);
    *to++ = group << 4 | (uint8_t)(x >> 8 & 1);
    *to++ = 0xC0 | p >> 1;
    *to++ = p & 1 ? 0xC0 : 0x80;
    list_at = to;
    ++listed;
}

/* A place in the middle of two pixels goes to the one that the street is at. */
#define PIXEL(s) (((s).at + 15) >> 4)

static void put_picture(const slide_t *sx, const slide_t *sy, uint8_t n)
{
    int16_t x = PIXEL(*sx) + WIN_X, y = 184 - PIXEL(*sy);
    const uint8_t *p = patterns[n];
    uint8_t k;

    for (k = 0; k != 4; ++k)
        if (p[k] != NO_PATTERN)
            put(k & 1 ? x + 16 : x, k & 2 ? y + 16 : y, p[k], sprite_group[n]);
}

void sprites_make(void)
{
    uint8_t k;
    static slide_t down;

    slide(&rider_at_x);
    slide(&rider_at_y);
    listed = 0;
    list_at = list;
    if (crash_n) {
        slide_set(&down, crash_y);
        put_picture(&rider_at_x, &down, crash_n);
    } else
        put_picture(&rider_at_x, &rider_at_y, rider_shown);
    for (k = 0; k != papers_shown; ++k) {
        slide(&paper_at_x[k]);
        slide(&paper_at_y[k]);
        if (!crash_n)
            put(PIXEL(paper_at_x[k]) + WIN_X, 200 - PIXEL(paper_at_y[k]), paper_pattern + turn_shown, sprite_group[0]);
    }
    if (pair_shown)
        for (k = 0; k != 2; ++k) {
            slide(&pair_at_x[k]);
            slide(&pair_at_y[k]);
            put_picture(&pair_at_x[k], &pair_at_y[k], pair_shown + k);
        }
    for (k = 0; k != THINGS; ++k) {
        slide(&thing_at_x[k]);
        slide(&thing_at_y[k]);
    }
    /* the lower one is in front */
    k = things_shown[0] && things_shown[1] && thing_at_y[1].at < thing_at_y[0].at;
    if (things_shown[k])
        put_picture(&thing_at_x[k], &thing_at_y[k], things_shown[k]);
    k ^= 1;
    if (things_shown[k])
        put_picture(&thing_at_x[k], &thing_at_y[k], things_shown[k]);
}

static void send(void)
{
    uint8_t n = listed;
    const uint8_t *p = list;

    IO_SPRITE_SLOT = 0;
    for (; n; --n) {
        IO_SPRITE_ATTRIBUTE = *p++;
        IO_SPRITE_ATTRIBUTE = *p++;
        IO_SPRITE_ATTRIBUTE = *p++;
        IO_SPRITE_ATTRIBUTE = *p++;
        IO_SPRITE_ATTRIBUTE = *p++;
    }
    for (n = listed; n < listed_was; ++n) {
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0x40;
        IO_SPRITE_ATTRIBUTE = 0;
    }
    listed_was = listed;
}

void sprites_show(void)
{
    send();
}

/* A day starts, or a full screen. */
void sprites_none(void)
{
    uint8_t k;

    crash_n = papers_shown = pair_shown = 0;
    for (k = 0; k != THINGS; ++k)
        things_shown[k] = 0;
    listed = 0;
    send();
}

/* The original draws a picture in the border above the high scores: 20 lines of
 * 9 blocks, each 32 pixels wide. Here each block is a wide sprite. */
#define A_BORDER 0xE74C
/* black, blue, red, magenta, green, cyan, yellow, white, as RRRGGGBB */
static const uint8_t logo_colours[8] = { 0x00, 0x03, 0xC0, 0xC3, 0x18, 0x1B, 0xD8, 0xDB };

void sprites_logo(uint8_t on)
{
    uint8_t column, half, r, c, v, k;
    uint8_t *to;

    if (!on) {
        sprites_none();
        sp_spr_clip_set(WIN_X, (uint8_t)(WIN_X + WIN_W - 1), WIN_Y, (uint8_t)(WIN_Y + WIN_H - 1));
        sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
        sprites_start();
        return;
    }
    for (k = 0; k != 8; ++k)
        sp_pal_9bit_set(RPC_SELECT_SPRITES_PALETTE_0, (LOGO_GROUP << 4) + LOGO_FIRST + k, logo_colours[k]);
    listed = 0;
    list_at = list;
    k = 0;
    for (column = 0; column != 9; ++column)
        for (half = 0; half != 2; ++half) {
            to = pattern;
            for (r = 0; r != 16; ++r) {
                v = CLEAR;
                if (r + (half << 4) < 20) {
                    v = peek(A_BORDER + column + 9 * (uint16_t)(r + (half << 4))) & 7;
                    v = v == 1 ? CLEAR : LOGO_FIRST + v;
                }
                v |= v << 4;
                for (c = 8; c; --c)
                    *to++ = v;
            }
            sp_spr_4bpp_pattern_upload(k, 1, pattern);
            to = list_at;
            *to++ = 16 + (column << 5);
            *to++ = 6 + (half << 4);
            *to++ = LOGO_GROUP << 4 | (column == 8);
            *to++ = 0xC0 | k >> 1;
            *to++ = (k & 1 ? 0xC0 : 0x80) | 0x08;       /* twice as wide */
            list_at = to;
            ++listed;
            ++k;
        }
    sp_spr_clip_set(0, 255, 0, 255);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER | RSLS_LAYER_PRIORITY_SLU | 0x40);
    send();
}
