/* The rules on a PC, with the street in black and white.
 *
 *   host MEMORY KEYS OUT [pass:name=value ...]
 *
 * MEMORY is the original's 64K, KEYS has a byte of KEY_* for each pass. OUT gets
 * the state and the picture of the street at the end of each pass (rules.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"
#include "rules/addresses.h"

static uint8_t mem[65536], script[1 << 20], ring[256][256];
static long script_n, passes;
static uint32_t counts[N_COUNT];
static uint8_t moved, course_tiles;     /* how far the world has moved, modulo 256 */
static FILE *f;
static struct { long at; uint8_t *var; int v; } pokes[4096];
static int poke_n;

static const struct { const char *name; uint8_t *var; } vars[] = {
    { "x", &rider_x }, { "lives", &lives }, { "day", &day }, { "papers", &papers_left }, { "safe", &safe },
    { "speed", &speed }, { "house", houses },
};

uint8_t peek(uint16_t a) { return mem[a]; }
uint16_t peek16(uint16_t a) { return mem[a] | mem[(uint16_t)(a + 1)] << 8; }
void poke(uint16_t a, uint8_t v) { mem[a] = v; }
uint8_t in_list(uint8_t tile, uint16_t list, uint8_t n) { return !!memchr(mem + list, tile, n); }
void count(int name, uint32_t n) { counts[name] += n; }

/* y upwards, 0 for the bottom line */
static void dot(uint8_t x, uint8_t y, uint8_t v) { ring[(uint8_t)(moved + y)][(uint8_t)(moved + x)] = v; }

static void cell(uint8_t column, uint8_t row, uint8_t tile)
{
    const uint8_t *p = mem + (course_tiles ? 0x5B1E : 0xF600) + 8 * tile;
    int x, y;

    if (moved & 7)
        printf("a strip between two cells\n");
    for (y = 0; y != 8; ++y)
        for (x = 0; x != 8; ++x)
            dot(8 * column + x, 8 * row + y, p[y] >> (7 - x) & 1);
}

/* A masked picture. y as in the rules. The rows that the original clips stay. */
static void stamp(uint8_t x, uint8_t y, const uint8_t *p, const uint8_t *mask, int bytes, int h, int clip)
{
    int r, c;

    for (r = 0; r != h; ++r)
        for (c = 0; c != 8 * bytes; ++c) {
            int bit = 7 - (c & 7), i = r * bytes + (c >> 3), yy = y + r;
            if (clip && (yy < 25 || yy >= 0x90))
                continue;
            if (p[i] >> bit & 1)
                dot(x + c, yy - 24, 1);
            else if (!(mask[i] >> bit & 1))
                dot(x + c, yy - 24, 0);
        }
}

void street_move(uint8_t n)
{
    int i;

    /* what comes in at the right is black */
    for (; n; --n) {
        ++moved;
        for (i = 0; i != 128; ++i)
            dot(183, i, 0);
    }
}

void street_strip(void)
{
    uint8_t n;

    for (n = 0; n != 23; ++n)
        cell(22 - n, 15, mem[map_at - n]);
    for (n = 1; n != 7; ++n)
        cell(22, 15 - n, mem[map_at - 28 * n]);
}

void street_black(uint8_t n) { while (n) cell(22, --n, 0); }

void street_edge(uint8_t top)
{
    cell(22, top, 0x70);
    cell(22, --top, 0x71);
    while (top)
        cell(22, --top, 0x0C);
}

void street_clear(void)
{
    memset(ring, 0, sizeof ring);
    moved = fine - speed;               /* a strip comes on a multiple of 8 */
}
void street_tiles(uint8_t course) { course_tiles = course; }

void street_low_clear(void)
{
    int x, y;

    for (y = 0; y != 48; ++y)
        for (x = 0; x != 184; ++x)
            dot(x, y, 0);
}

void street_overlay(uint8_t x, uint8_t y, uint8_t tile)
{
    if (x < 0xE6)
        stamp(x, y, mem + 0xF600 + 8 * tile, mem + 0xF608 + 8 * tile, 1, 8, 0);
}

void street_stamp(uint8_t x, uint8_t y, uint16_t sprite)
{
    const uint8_t *p = mem + 0x6850 + sprite;

    stamp(x, y, p, p + 72, 3, 24, 1);
}

void street_paper(uint8_t x, uint8_t y) { stamp(x, y, mem + 0xE9B2, mem + 0xE9BA, 1, 8, 0); }

static void p8(int v) { fputc(v & 255, f); }
static void p16(int v) { p8(v); p8(v >> 8); }

static void done(void)
{
    fclose(f);
    exit(0);
}

void pass_done(void)
{
    int i, x, y;
    uint32_t sum = 0;

    p8(rider_x); p8(rider_y); p8(rider_dx); p16(rider_sprite); p16(pedal); p8(jump); p8(speed); p8(speed_now);
    p8(fine); p8(crashed); p8(safe); p8(hit_tile); p8(paper_n); p8(papers_left); p8(throw_wait); p8(paper_turn);
    p8(papers_fly); p8(thing_n); p8(things_on); p16(thing_plan); p8(pair.state); p8(pair.strips);
    for (i = 0; i != 5; ++i)
        p8(pair.state ? (&pair.x1)[i == 4 ? 0 : i] : 0);
    p8(lives); p8(day); p8(houses_gone); p8(training); p8(on_course); p8(course_wait); p8(course_edge); p8(day_over);
    p16(map_at);
    fwrite(score, 6, 1, f); fwrite(bonus, 6, 1, f); fwrite(timer, 6, 1, f); fwrite(houses, HOUSES, 1, f);
    for (i = 0; i != PAPERS; ++i) {
        const paper_t *p = papers + i;
        int on = i < paper_n;
        p8(on ? p->x : 0); p8(on ? p->y : 0); p8(on ? p->speed : 0);
    }
    for (i = 0; i != THINGS; ++i) {
        const thing_t *t = things + i;
        int on = i < thing_n;
        p8(on ? t->active : 0);
        on = on && t->active;
        p16(on ? t->script : 0); p8(on ? t->x : 0); p8(on ? t->y : 0); p16(on ? t->sprite : 0); p8(on ? t->mode : 0);
        p8(on ? t->left : 0);
    }
    for (i = 0x8C80; i != 0xBAE0; ++i)
        sum = sum * 31 + mem[i];
    p16(sum); p16(sum >> 16);
    /* 119 lines of 22 bytes: the original does not keep the lowest one whole */
    for (y = 0; y != 120; ++y)
        for (x = 0; x != 22; ++x) {
            int v = 0;
            for (i = 0; i != 8; ++i)
                v = v << 1 | ring[(uint8_t)(moved + y)][(uint8_t)(moved + 8 * x + i)];
            p8(v);
        }
    for (i = 0; i != N_COUNT; ++i) {
        p16(counts[i]); p16(counts[i] >> 16);
        counts[i] = 0;
    }
    ++passes;
    for (i = 0; i != poke_n; ++i)
        if (pokes[i].at == passes)
            *pokes[i].var = pokes[i].v;
    if (passes == script_n)
        done();
}

uint8_t keys(void) { return passes < script_n ? script[passes] : 0; }

void spend(void) {}
void rest(uint16_t n) { (void)n; }
void beep(uint16_t de, uint16_t hl) { (void)de; (void)hl; ++counts[N_SOUND]; }
void noise(uint16_t n, uint8_t delay) { (void)n; (void)delay; ++counts[N_SOUND]; }
void buzz(uint16_t n) { (void)n; ++counts[N_SOUND]; }
void tune(uint16_t a) { (void)a; }
void crash_show(uint16_t sprite, uint8_t y) { (void)sprite; (void)y; }
void ticker(uint8_t which) { (void)which; }
void screen_panel(void) {}
void screen_results(void) {}
void results_mark(uint8_t what, uint8_t n) { (void)what; (void)n; }
void results_text(uint8_t what) { (void)what; }
void screen_wipe(void) {}
void scores_new(uint8_t place)
{
    fwrite("SCORES", 6, 1, f);
    p8(place);
    fwrite(mem + 0xE668, 90, 1, f);
    done();
}
void scores_wait(void) {}
uint8_t title(void) { return 1; }

int main(int argc, char **argv)
{
    FILE *in = fopen(argv[1], "rb");
    int i, n;

    if (!in || fread(mem, 1, 65536, in) != 65536)
        return 1;
    fclose(in);
    in = fopen(argv[2], "rb");
    script_n = in ? (long)fread(script, 1, sizeof script, in) : 0;
    f = fopen(argv[3], "wb");
    if (!script_n || !f)
        return 1;
    for (i = 4; i < argc && i < 4100; ++i) {
        char name[16];
        long at;
        int v;
        if (sscanf(argv[i], "%ld:%15[a-z]=%d", &at, name, &v) != 3)
            return 1;
        for (n = 0; n != sizeof vars / sizeof *vars; ++n)
            if (!strcmp(name, vars[n].name)) {
                pokes[poke_n].at = at;
                pokes[poke_n].var = vars[n].var;
                pokes[poke_n++].v = v;
            }
    }
    for (i = 0; i != HOUSES; ++i)
        houses[i] = mem[A_HOUSES + 2 + 3 * i];
    game();
    return 0;
}
