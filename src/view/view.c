/* The buffers, the places on their way, and what the rules ask for. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "rules/rules.h"
#include "view/view.h"

uint8_t hidden_page = PAGE_L2_B, buffer_no = 1, in_street;

/* --- places on their way ---------------------------------------------------*/

void slide_set(slide_t *s, int16_t to)
{
    s->at = s->to = to << 4;
    s->step = 0;
}

void slide_by(slide_t *s, int16_t to, int8_t d, uint8_t n)
{
    int16_t way = (int16_t)d << 4;

    s->to = to << 4;
    s->at = s->to - way;
    s->step = way / (int8_t)n;
}

void slide(slide_t *s)
{
    if (!s->step)
        return;
    s->at += s->step;
    if (s->step > 0 ? s->at >= s->to - (s->step >> 1) : s->at <= s->to - (s->step >> 1)) {
        s->at = s->to;
        s->step = 0;
    }
}

/* --- the buffers -----------------------------------------------------------*/

uint8_t *screen_row(uint8_t y)
{
    ZXN_WRITE_MMU0(hidden_page + (y >> 5));
    return AT(WIN_TO + ((uint16_t)(y & 0x1F) << 8));
}

void page_fill(uint8_t page, uint8_t v)
{
    ZXN_WRITE_MMU0(page);
    sp_dma_fill(AT(WIN_TO), 0x2000, v);
}

void screen_fill(uint8_t v)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        page_fill(hidden_page + n, v);
}

void draw_hidden(void)
{
    hidden_page = buffer_no ? PAGE_L2_B : PAGE_L2_A;
}

void flip(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, hidden_page >> 1);
    buffer_no ^= 1;
    draw_hidden();
}

static void make(void)
{
    if (!in_street)
        return;
    street_make();
    panel_make();
    sprites_make();
}

static void show(void)
{
    if (!in_street)
        return;
    flip();
    sprites_show();
}

void pictures(uint8_t n)
{
    for (; n; --n) {
        uint8_t f = frames;
        make();
        while (frames == f)
            ;
        show();
    }
    seen = frames;
}

static void view_start(void)
{
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    screen_fill(0);
    flip();
    screen_fill(0);
    street_begin();
    sprites_start();
}

void *view_entry(void *arg)
{
    view_t *v = arg;
    uint8_t n = (uint8_t)v->n;

    switch (v->what) {
    case V_START:
        view_start();
        break;
    case V_MAKE:
        make();
        break;
    case V_SHOW:
        show();
        break;
    case V_PASS:
        street_pass(n);
        sprites_pass(n);
        break;
    case V_CRASH:
        sprites_crash(v->n, v->y);
        break;
    case V_TICKER:
        ticker_run(n);
        break;
    case V_PANEL:
        panel_begin();
        break;
    case V_RESULTS:
        results_draw();
        break;
    case V_MARK:
        results_do(v->x, n);
        break;
    case V_TEXT:
        results_say(n);
        break;
    case V_WIPE:
        wipe();
        break;
    case V_SCORES:
        scores_draw(n);
        break;
    case V_SCORES_WAIT:
        scores_hold();
        break;
    case V_TITLE:
        title_run((uint8_t *)v->n);
        break;
    default:
        street_do(v);
    }
    return 0;
}
