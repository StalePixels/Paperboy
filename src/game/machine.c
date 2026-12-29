/* The clock, the keys, and the sound of the rules.
 *
 * The rules add up the time of the original in `cost`. spend() lets that time
 * go by: for each frame that is over, it makes a picture and waits for the
 * interrupt. When the program is late, it leaves out pictures and not time.
 *
 * MMU0 and MMU1 are windows for pages. A function maps the one that it uses and
 * does not put it back. The interrupts use neither. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "spooge.h"

/* A frame in units of 8 T-states of 3.5 MHz: the lines of the Next's own video
 * timing at 3.5 MHz. */
#define FRAME_50 8863           /* 311 lines of 228 T-states */
#define FRAME_60 7524           /* 264 lines of 228 T-states */

volatile uint8_t frames;
uint8_t sixty;
uint16_t shown, missed;

static uint16_t frame_time, clock;
uint8_t seen;

/* --- the interrupts --------------------------------------------------------*/

/* 32-byte aligned, inside this. */
static uint8_t vectors[63];
void frame_isr(void);
void note_isr(void);

void machine_on(void)
{
    uint8_t *v = (uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0);

    sp_irq_im2_on(v, 0);
    intrinsic_di();
    *(uint16_t *)(v + 22) = (uint16_t)frame_isr;
    *(uint16_t *)(v + 6) = (uint16_t)note_isr;  /* CTC channel 0 */
    ZXN_NEXTREG(REG_INTERRUPT_ENABLE_1, 0x01);
    sixty = sp_video_is_60hz();
    frame_time = sixty ? FRAME_60 : FRAME_50;
    intrinsic_ei();
    seen = frames;
}

/* --- time ------------------------------------------------------------------*/

static void frame_over(void)
{
    ++seen;
    if ((int8_t)(frames - seen) >= 0) {
        /* late: this frame has begun already */
        ++missed;
        if ((uint8_t)(frames - seen) > 12)
            seen = frames;
        return;
    }
    view(V_MAKE, 0);
    /* the interrupt can have come while the picture was made */
    while ((int8_t)(frames - seen) < 0)
        ;
    view(V_SHOW, 0);
    ++shown;
}

static uint16_t after_sound;    /* the time since the last sound ended, without what is in cost */
static uint16_t cost_then;      /* cost at the end of the last sound */

static uint8_t pass_new;        /* the state has new places, and no picture yet */

void pass_done(void)
{
    pass_new = 1;
}

void spend(void)
{
    uint16_t c = cost, to, part = c - cost_then;
    uint8_t n;

    if (pass_new) {
        /* the way to the new places takes the time of the pass */
        pass_new = 0;
        for (n = 1, to = c >> 1; to > frame_time - (frame_time >> 2); to -= frame_time >> 1)
            ++n;
        view(V_PASS, n);
    }

    after_sound = after_sound + part < part ? 0xFFFF : after_sound + part;
    cost_then = 0;
    cost = 0;
    for (;;) {
        to = frame_time - clock;
        if (c < to)
            break;
        c -= to;
        clock = 0;
        frame_over();
    }
    clock += c;
}

void rest(uint16_t n)
{
    spend();
    while (n > 256) {
        cost = 0x8000;
        spend();
        n -= 256;
    }
    cost = n << 7;
    spend();
}

/* --- sound -----------------------------------------------------------------*/

/* A note in the ring: wait `ticks`, then the speaker changes, `edges` times. A
 * tick is 2 T-states of 3.5 MHz, 16 of 28 MHz. */

extern volatile uint8_t note_in, note_out, note_busy;
void note_start(void);          /* sound.asm */

static void note(uint16_t ticks, uint16_t edges)
{
    uint8_t *p;

    /* a full ring: it plays some first */
    while ((uint8_t)(note_in + 1) == note_out)
        if (!note_busy)
            note_start();
    p = notes + note_in;
    p[0] = (uint8_t)ticks;
    p[256] = (uint8_t)(ticks >> 8);
    p[512] = (uint8_t)edges;
    p[768] = (uint8_t)(edges >> 8);
    ++note_in;
}

/* The time from the end of the last sound to this one. After a silence it is
 * the time from the start of this frame. */
static uint16_t pause(void)
{
    uint16_t t = cost - cost_then;

    if (note_busy)
        t = t + after_sound < t ? 0xFFFF : t + after_sound;
    else
        t = cost + clock;
    after_sound = 0;
    return t > 16000 ? 64000 : t << 2;
}

#define LEAD 0x2000             /* 19 ms */
#define FIRST_WAIT 87           /* the ROM makes its first change after a short time */

void beep(uint16_t de, uint16_t hl)
{
    uint16_t half = 2 * hl + 59, edges = 2 * de + 2;
    uint32_t t;

    /* leave room in `cost`. The last part of a note stays in it, so that this one
     * comes in time */
    if (cost > 0x8000) {
        t = cost - cost_then;
        if (note_busy && t < 0x1000) {
            cost -= LEAD;
            cost_then = cost;
            spend();
            after_sound = (uint16_t)t;
            cost = cost_then = LEAD;
        } else
            spend();
    }
    note(pause() + FIRST_WAIT, 1);
    note(half, edges - 1);
    t = ((uint32_t)(edges - 1) * half + FIRST_WAIT) >> 2;
    /* the rest stays in `cost`, so that the next note comes in time */
    while (t > 0x6000) {
        cost += 0x4000;
        t -= 0x4000;
        cost_then = cost;
        if (!note_busy)
            note_start();
        spend();
    }
    cost += (uint16_t)t;
    cost_then = cost;
    if (!note_busy)
        note_start();
}

/* The end of a sound that took `t` units of 8 T-states. */
static void sounded(uint16_t t)
{
    cost += t;
    cost_then = cost;
    if (!note_busy)
        note_start();
    spend();
}

/* A row of times with the same level is one wait. The interrupt cannot make one
 * shorter than SHORTEST. What such a wait has too much, the next ones have less,
 * so the sound keeps its length. */
#define SHORTEST 64
static uint16_t run, debt;
static uint8_t level;

static uint16_t settle(uint16_t ticks)
{
    uint16_t more = ticks > SHORTEST ? ticks - SHORTEST : 0;

    if (more > debt)
        more = debt;
    ticks -= more;
    debt -= more;
    if (ticks < SHORTEST) {
        debt += SHORTEST - ticks;
        ticks = SHORTEST;
    }
    return ticks;
}

static void level_set(uint8_t v, uint16_t ticks)
{
    if (v != level) {
        level = v;
        note(settle(run), 1);
        run = 0;
    }
    run += ticks;
}

/* The first wait of a sound. */
static void level_begin(void)
{
    if (cost > 0x4000)
        spend();
    run = pause() + 1;
    debt = 0;
}

/* The noise of a throw has some 240 changes. Its waits are always the same, so
 * they are worked out once. */
#define THROW_BYTES 512
#define THROW_TICKS 33
static uint16_t throw_waits[256];
static uint8_t throw_n;

void noise_prepare(void)
{
    const uint8_t *p = noise_runs;
    uint16_t *to = throw_waits;

    /* the first wait goes on from the pause: 0 when the noise starts with a change */
    *to++ = noise_first ? 0 : *p++ * THROW_TICKS;
    debt = 0;
    while (*p)
        *to++ = settle(*p++ * THROW_TICKS);
    throw_n = (uint8_t)(to - throw_waits);
    if (!(throw_n & 1))
        return;
    /* the speaker is off at the end: an even number of changes */
    --throw_n;
}

static void throw_noise(void)
{
    const uint16_t *p = throw_waits;
    uint8_t i, n;

    while ((uint8_t)(note_out - note_in - 1) < throw_n)
        if (!note_busy)
            note_start();
    note(settle(run + *p++), 1);
    i = note_in;
    for (n = throw_n - 1; n; --n, ++i) {
        notes[i] = (uint8_t)*p;
        (notes + 256)[i] = (uint8_t)(*p++ >> 8);
        (notes + 512)[i] = 1;
        (notes + 768)[i] = 0;
    }
    note_in = i;
    sounded(THROW_BYTES * THROW_TICKS >> 2);
}

/* Bit 4 of the ROM's bytes, one after the other. */
void noise(uint16_t n, uint8_t delay)
{
    uint16_t left = n, ticks = (54 + 13 * (uint16_t)delay) >> 1;
    uint8_t k, v = noise_first;
    const uint8_t *p = noise_runs;

    level_begin();
    if (n == THROW_BYTES) {
        throw_noise();
        return;
    }
    while (left) {
        k = *p;
        if (!k || k > left)
            k = (uint8_t)left;
        else
            ++p;
        level_set(v, k * ticks);
        v ^= 0x10;
        left -= k;
    }
    level_set(0, 1);
    sounded((uint16_t)((uint32_t)ticks * n >> 2));
}

/* Bit 4 of a count down, and it goes faster. The bit stays for 16 counts. */
void buzz(uint16_t n)
{
    uint16_t ticks, t = 0;
    uint8_t k;

    level_begin();
    while (n) {
        k = (uint8_t)n & 0x0F;
        if (n > 0x0F)
            ++k;                        /* 0 counts too, but not the last one */
        ticks = k * (uint16_t)(uint8_t)((86 + 13 * (uint8_t)(n >> 8)) >> 1);
        t += ticks >> 2;
        level_set((uint8_t)n & 0x10, ticks);
        n -= k;
    }
    level_set(0, 1);
    sounded(t);
}

void hiss(uint16_t n)
{
    static uint16_t s = 1;
    uint16_t t = n * 20;

    level_begin();
    for (; n; --n) {
        s = s & 1 ? s >> 1 ^ 0xB400 : s >> 1;
        level_set((uint8_t)s & 0x10, 82);
    }
    level_set(0, 1);
    sounded(t);
}

/* Records of 3 bytes: the note, and its length. */
#define A_PERIODS 0x7477

void tune(uint16_t address)
{
    uint8_t n;

    for (; n = peek(address), n != 0xFF; address += 3) {
        beep(peek16(address + 1), peek16(A_PERIODS + 2 * n));
        cost += 40;
    }
    spend();
}

/* --- keys ------------------------------------------------------------------*/

/* Five pairs of a half row and its bit, in the order of KEY_*. */
#define A_KEYS 0xBD33

uint8_t keys(void)
{
    uint16_t k;
    uint8_t bit, out = 0;

    if (controls == 3)
        return z80_inp(0x001F) & 0x1F;
    k = A_KEYS + 10 * controls;
    for (bit = 1; bit != 0x20; bit <<= 1, k += 2)
        if (!(z80_inp((uint16_t)peek(k) << 8 | 0xFE) & peek(k + 1)))
            out |= bit;
    return out;
}

uint8_t chance(void)
{
    return frames ^ (uint8_t)clock;
}

/* --- the original's bytes --------------------------------------------------*/

uint8_t peek(uint16_t address)
{
    ZXN_WRITE_MMU1(ORIG_PAGE(address));
    return *AT(WIN_FROM | (address & 0x1FFF));
}

uint16_t peek16(uint16_t address)
{
    uint8_t lo = peek(address);

    return (uint16_t)peek(address + 1) << 8 | lo;
}

/* A list is inside one page. */
uint8_t in_list(uint8_t tile, uint16_t list, uint8_t n)
{
    const uint8_t *p = AT(WIN_FROM | (list & 0x1FFF));

    ZXN_WRITE_MMU1(ORIG_PAGE(list));
    for (; n; --n)
        if (*p++ == tile)
            return 1;
    return 0;
}

void poke(uint16_t address, uint8_t v)
{
    ZXN_WRITE_MMU1(ORIG_PAGE(address));
    *AT(WIN_FROM | (address & 0x1FFF)) = v;
}

/* --- the bank of the drawing -----------------------------------------------*/

void view_at(uint8_t what, uint8_t x, uint8_t y, uint16_t n)
{
    static view_t v;

    v.what = what;
    v.x = x;
    v.y = y;
    v.n = n;
    sp_far16_ptr(view_entry, &v, SP_BANK16(BANK_VIEW));
}

void view(uint8_t what, uint16_t n)
{
    view_at(what, 0, 0, n);
}

void street_move(uint8_t n) { view(V_MOVE, n); }
void street_strip(void) { view(V_STRIP, 0); }
void street_edge(uint8_t top) { view(V_EDGE, top); }
void street_black(uint8_t n) { view(V_BLACK, n); }
void street_clear(void) { view(V_CLEAR, 0); }
void street_low_clear(void) { view(V_LOW_CLEAR, 0); }
void street_tiles(uint8_t course) { view(V_TILES, course); }
void street_overlay(uint8_t x, uint8_t y, uint8_t tile) { view_at(V_OVERLAY, x, y, tile); }
void street_stamp(uint8_t x, uint8_t y, uint16_t sprite) { view_at(V_STAMP, x, y, sprite); }
void street_paper(uint8_t x, uint8_t y) { view_at(V_PAPER, x, y, 0); }
void crash_show(uint16_t sprite, uint8_t y) { view_at(V_CRASH, 0, y, sprite); }
void ticker(uint8_t which) { view(V_TICKER, which); }
void screen_panel(void) { view(V_PANEL, 0); }
void screen_results(void) { view(V_RESULTS, 0); }
void results_mark(uint8_t what, uint8_t n) { view_at(V_MARK, what, 0, n); }
void results_text(uint8_t what) { view(V_TEXT, what); }
void screen_wipe(void) { view(V_WIPE, 0); }
void scores_new(uint8_t place) { view(V_SCORES, place); }
void scores_wait(void) { view(V_SCORES_WAIT, 0); }

uint8_t title(void)
{
    static uint8_t start;

    view(V_TITLE, (uint16_t)&start);
    return start;
}
