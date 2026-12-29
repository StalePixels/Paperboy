/* The panel: the digits, the lives, the papers and the ticker. And the letters
 * for the full screens.
 *
 * `drawn` has what each buffer shows. A part that differs from the state is
 * taken from the picture of the panel again, and then drawn. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "rules/rules.h"
#include "view/view.h"

typedef struct {
    uint8_t score[6], other[6];         /* the bonus, or the timer */
    uint8_t lives, papers, word, line;
} drawn_t;
static drawn_t drawn[2];

#define NEVER 0xFF

/* Texts and characters of the original. */
#define A_FONT 0xED01
#define A_SCORE 0xE96F
#define A_BONUS 0xE97B
#define A_TIMER 0xC904
#define CH_0 0x3B
#define C_BOY 0x46
#define C_ROLL 0x89            /* 4 parts: two above, two below and 1 to the left */

/* --- pieces ----------------------------------------------------------------*/

/* A part of the picture to the buffer. */
static void piece(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t *to;

    for (; h; --h, ++y) {
        to = screen_row(y) + x;
        ZXN_WRITE_MMU1(PAGE_PANEL + (y >> 5));
        sp_dma_copy(to + WIN_FROM, to, w);
    }
}

void letter(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp)
{
    static uint8_t rows[8];
    uint8_t n, bits, *p;
    uint16_t a = A_FONT + 8 * (uint16_t)c;

    for (n = 0; n != 8; ++n)
        rows[n] = peek(a + n);
    for (n = 0; n != 8; ++n, ++y) {
        p = screen_row(y) + x;
        for (bits = rows[n]; bits; bits <<= 1, ++p)
            if (bits & 0x80)
                *p = ramp + n;
    }
}

void text(uint8_t x, uint8_t y, uint16_t address, uint8_t ramp)
{
    uint8_t c;

    for (; c = peek(address), c != 0xFF; ++address, x += 8)
        letter(x, y, c, ramp);
}

void text_tall(uint8_t x, uint8_t y, uint16_t address, uint8_t ramp)
{
    uint8_t c;

    for (; c = peek(address), c != 0xFF; ++address, x += 8) {
        letter(x, y, c, ramp);
        letter(x, y + 8, c == 0x20 ? c : c + 1, ramp + 8);
    }
}

void digits_draw(uint8_t x, uint8_t y, const uint8_t *d, uint8_t ramp)
{
    uint8_t n;

    for (n = 6; n; --n, x += 8)
        letter(x, y, CH_0 + *d++, ramp);
}

/* --- the parts -------------------------------------------------------------*/

/* Digits that changed. */
static void digits_make(uint8_t x, const uint8_t *now, uint8_t *was)
{
    uint8_t n;

    for (n = 6; n; --n, ++now, ++was, x += 8)
        if (*now != *was) {
            *was = *now;
            piece(x, 24, 8, 8);
            letter(x, 24, CH_0 + *now, RAMP_DIGIT);
        }
}

/* Paper n of 10, from the bottom right. */
static void paper_piece(uint8_t n, uint8_t full)
{
    uint8_t x = n & 1 ? 192 : 216, y = 160 - 24 * (n >> 1);

    if (!full) {
        piece(x, y, 24, 16);
        return;
    }
    letter(x + 8, y, C_ROLL, RAMP_PAPER);
    letter(x + 16, y, (uint8_t)(C_ROLL + 3), RAMP_PAPER);
    letter(x, y + 8, (uint8_t)(C_ROLL + 1), (uint8_t)(RAMP_PAPER + 8));
    letter(x + 8, y + 8, (uint8_t)(C_ROLL + 2), (uint8_t)(RAMP_PAPER + 8));
}

/* --- the ticker ------------------------------------------------------------*/

#define TICKER_X 64
#define TICKER_Y 40
#define TICKER_W 120

static uint8_t ticker_on, ticker_x;     /* the first column of the raster that shows */

static void line_copy(void)
{
    uint8_t r, first = (uint8_t)-ticker_x;
    uint8_t *to;

    if (!first || first > TICKER_W)
        first = TICKER_W;
    for (r = 0; r != 16; ++r) {
        to = screen_row(TICKER_Y + r) + TICKER_X;
        ZXN_WRITE_MMU1(PAGE_LINES);
        sp_dma_copy(AT(WIN_FROM + ((uint16_t)r << 8 | ticker_x)), to, first);
        if (first != TICKER_W)
            sp_dma_copy(AT(WIN_FROM + ((uint16_t)r << 8)), to + first, TICKER_W - first);
    }
}

/* A letter of the text, 8 x 16, to a column of the raster. */
static void line_letter(uint8_t x, uint8_t c)
{
    uint8_t half, r, k, bits;
    uint8_t *to;

    for (half = 0; half != 2; ++half) {
        for (r = 0; r != 8; ++r) {
            bits = c ? peek(A_FONT + 8 * (uint16_t)(c == 0x20 ? c : c + half) + r) : 0;
            ZXN_WRITE_MMU0(PAGE_LINES);
            to = AT(WIN_TO + ((uint16_t)(half << 3 | r) << 8 | x));
            for (k = 8; k; --k, bits <<= 1)
                *to++ = bits & 0x80 ? RAMP_TICKER + (half << 3 | r) : COLOUR_BLACK;
        }
    }
}

#define A_TICKER_CRASH  0xCF12          /* 4 texts of 18 characters */
#define A_TICKER_THANKS 0xCEFD
#define A_TICKER_END    0xCF05
#define A_TICKER_FIRED  0xCF5A
#define A_DAYS          0xD5F7          /* 7 texts of 10 */
#define TICKER_LETTERS  36

void ticker_run(uint8_t which)
{
    uint16_t a = A_DAYS + 10 * (uint16_t)day;
    uint8_t n, k, c = 0, x;

    if (which == 1)
        a = A_TICKER_CRASH + 18 * (uint16_t)(chance() & 3);
    else if (which == 3)
        a = A_TICKER_END;
    else if (which == 4)
        a = A_TICKER_FIRED;
    else if (which == 5)
        a = A_TICKER_THANKS;
    page_fill(PAGE_LINES, COLOUR_BLACK);
    ticker_on = 1;
    ticker_x = (uint8_t)-TICKER_W;
    x = 0;
    for (n = TICKER_LETTERS; n; --n) {
        if (c != 0xFF)
            c = peek(a++);
        line_letter(x, c == 0xFF ? 0 : c);
        x += 8;
        /* 2 pixels for each picture, 50 times a second */
        for (k = 4; k; --k) {
            ticker_x += 2;
            pictures(1);
        }
    }
    ticker_on = 0;
}

/* --- a picture -------------------------------------------------------------*/

void panel_make(void)
{
    drawn_t *d = drawn + buffer_no;
    uint8_t n;

    digits_make(8, score, d->score);
    digits_make(200, training ? timer : bonus, d->other);
    if (d->word != training) {
        d->word = training;
        piece(200, 8, 48, 8);
        text(training ? 200 : 208, 8, training ? A_TIMER : A_BONUS, RAMP_LABEL);
    }
    if (d->lives != lives) {
        d->lives = lives;
        piece(8, 40, 48, 8);
        for (n = 0; n != lives && n != 5; ++n)
            letter(8 + (n << 3), 40, C_BOY, RAMP_LIFE);
    }
    for (; d->papers < papers_left; ++d->papers)
        paper_piece(d->papers, 1);
    while (d->papers > papers_left)
        paper_piece(--d->papers, 0);
    if (ticker_on || d->line) {
        if (!ticker_on)
            piece(TICKER_X, TICKER_Y, TICKER_W, 16);
        else
            line_copy();
        d->line = ticker_on;
    }
}

void panel_begin(void)
{
    uint8_t k, n;
    drawn_t *d;

    sprites_none();
    draw_hidden();
    for (k = 0; k != 2; ++k) {
        for (n = 0; n != 6; ++n) {
            ZXN_WRITE_MMU0(hidden_page + n);
            ZXN_WRITE_MMU1(PAGE_PANEL + n);
            sp_dma_copy(AT(WIN_FROM), AT(WIN_TO), 0x2000);
        }
        d = drawn + buffer_no;
        memset(d, NEVER, sizeof *d);
        d->papers = d->line = 0;
        text(8, 8, A_SCORE, RAMP_LABEL);
        in_street = 1;
        panel_make();
        flip();
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
}
