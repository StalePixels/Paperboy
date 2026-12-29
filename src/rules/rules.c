/* A pass of the game: the rider, the papers, what comes the other way, and the
 * street. docs/map.md describes each rule. */
#include "rules/rules.h"
#include "rules/addresses.h"

#define X_LEFT   5
#define X_RIGHT  0x94
#define X_ROAD   0x82           /* on the course the rider falls from here on */
#define RIDER_Y  0x30
#define NEW_Y    0xB1           /* things come in at the top */

/* The map as the rider's or a paper's pixel sees it. */
static uint16_t cell_at;        /* the address of the last tile looked up */
static uint8_t cell_x, cell_y;  /* its pixel */


/* The tile under a pixel. Out of the map it is 0, and cell_at stays. */
static uint8_t look(uint8_t x, uint8_t y)
{
    uint8_t row = 0x13 - (y >> 3), n = (x >> 3) + row;

    if (n >= 0x1F)
        return 0;
    /* below the fourth row the original reads after the end of its table */
    cell_at = map_at - (peek(A_ROW_LOW + row) | (uint16_t)peek(A_ROW_HIGH + row) << 8) + (uint8_t)(n + 5);
    return peek(cell_at);
}

/* --- digits ----------------------------------------------------------------*/

static void digit_add(uint8_t *d, uint8_t n)
{
    *d += n;
    while (*d >= 10) {
        *d -= 10;
        ++*--d;
    }
}

/* Digits 3 and 4 of 6. The last digit is always 0. */
void digits_add(uint8_t *digits, uint8_t hundreds, uint8_t tens)
{
    digit_add(digits + 4, tens);
    digit_add(digits + 3, hundreds);
}

/* Takes 1 from the first 5 digits. 0 when they are 0 already. */
uint8_t digits_take(uint8_t *digits)
{
    uint8_t *d = digits + 4;

    if (!(digits[0] | digits[1] | digits[2] | digits[3] | digits[4]))
        return 0;
    while (!*d)
        *d-- = 9;
    --*d;
    return 1;
}

void score_add(uint8_t hundreds, uint8_t tens)
{
    digits_add(score, hundreds, tens);
    COST(DIGITS, 1);
}

static void bonus_add(uint8_t hundreds, uint8_t tens)
{
    digits_add(bonus, hundreds, tens);
    COST(DIGITS, 1);
}

/* --- the start of a day ----------------------------------------------------*/

void papers_full(void)
{
    papers_left = 10;
}

/* The start values are in the original. */
void rider_reset(void)
{
    rider_x = peek(A_RIDER);
    rider_y = peek(A_RIDER + 1);
    rider_dx = 0;
    rider_sprite = peek16(A_RIDER + 3);
    throw_wait = peek(A_RIDER + 5);
    paper_n = 0;
    papers_fly = 0;
    things_on = 0;
    thing_n = 0;
    crashed = 0;
    paper_turn = peek(A_RIDER + 13) >> 4;
    papers_left = peek(A_RIDER + 14);
    pedal = 0;
}

void day_reset(void)
{
    uint8_t n;

    speed = peek(A_DAY);
    safe = peek(A_DAY + 1);
    course_edge = peek(A_DAY + 2);
    pair.state = PAIR_NONE;
    course_wait = 0;
    on_course = 0;
    day_over = 0;
    training = 0;
    houses_gone = 0;
    thing_plan = peek16(A_DAY + 11);
    for (n = 0; n != 6; ++n)
        bonus[n] = timer[n] = 0;
    map_at = A_STREET;
}

/* Tiles that papers changed get their first look. */
void map_repair(void)
{
    uint16_t a = A_REPAIR, n = L_REPAIR;
    uint8_t v;

    for (; n; --n, ++a) {
        v = peek(a);
        if (v == 0xC5)
            poke(a, 0x4E);
        else if (v == 0xC7)
            poke(a, 0x7D);
        else if (v == 0xBE)
            poke(a, 0x89);
        else if (v == 0xBD)
            poke(a, 0x69);
        else if (v == 0xC0)
            poke(a, 0x26);
    }
}

/* --- the street ------------------------------------------------------------*/

static void pair_start(uint8_t state, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint16_t sprite)
{
    pair.state = state;
    pair.x1 = x1;
    pair.y1 = y1;
    pair.x2 = x2;
    pair.y2 = y2;
    pair.strips = 0;
    pair.sprite = sprite;
}

/* The next thing of the plan comes, on the days that have it. */
static void thing_start(void)
{
    uint8_t v;
    uint16_t a;
    thing_t *t;

    if (thing_n == THINGS)
        return;
    v = peek(thing_plan++);
    if (day < (v & 7))
        return;
    a = peek16(A_PLAN + (v >> 4 << 1));
    t = things + thing_n++;
    t->script = a + 4;
    t->active = 1;
    t->x = peek(a);
    t->y = NEW_Y;
    t->sprite = peek16(a + 1);
    t->mode = peek(a + 3);
    t->left = peek(a + 5);
    things_on = 1;
}

/* After the last house of the street comes the course. */
static void training_start(void)
{
    training = 1;
    map_at = A_TRAINING;
    course_wait = 0x15;
    safe = 0x12;
    course_edge = 15;
    timer[2] = 3;
    digits_take(timer);
}

static void course_step(void)
{
    if (--course_wait < 15 && course_wait) {
        street_black(course_edge);
        --course_edge;
    }
    if (course_wait == 7)
        on_course = 1;
    else if (course_wait == 15) {
        map_at = A_COURSE;
        street_tiles(1);
    }
}

static void strip(void)
{
    uint8_t mark;

    street_strip();
    COST(STRIP, 1);
    map_at += 29;
    if (on_course)
        street_edge(8);
    if (course_wait)
        course_step();
    if (safe)
        --safe;
    mark = peek(map_at + 35);
    if (mark == 0x12 || mark == 0x34)
        ++houses_gone;
    else if (mark == 0xFD)
        training_start();
    else if (mark >= 0xFE)
        thing_start();
    else if (mark == 0xEB)
        pair_start(PAIR_COMES, 0xA6, 0x3E, 0xB2, 0x4A, T_CAR_FRONT);
    else if (mark == 0xEC && !training) {
        pair_start(PAIR_WAITS, 0x00, 0x90, 0x18, 0x90, T_CAR_SIDE);
        pair.wait = 2;
    }
    if (pair.state)
        ++pair.strips;
}

static void street_step(void)
{
    street_move(speed_now);
    if (speed_now == 1)
        COST(MOVE1, 1);
    else if (speed_now == 2)
        COST(MOVE2, 1);
    else
        COST(MOVE4, 1);
    if (fine == 8) {
        strip();
        fine = speed;
    } else
        fine += speed;
}

/* The speed changes only where the next one keeps to the cells. */
static void second_gear(void)
{
    if (fine == 2 || fine == 4)
        speed = 2;
}

static void faster(void)
{
    uint8_t was = speed;

    pedal = pedal ? 0 : 3 * SPRITE_BYTES;
    if (was == 1)
        second_gear();
    if (was == 2 && fine == 4)
        speed = 4;
}

void slower(void)
{
    uint8_t was = speed;

    if (was == 4)
        second_gear();
    else if (was == 2)
        speed = 1;
    if (was != 1)
        noise(10, 100);
    street_step();
}

/* A pass with no picture. */
static void hidden_pass(void)
{
    COST(HIDDEN, 1);
    spend();
}

/* The first 24 passes of a day have no picture. */
void street_start(void)
{
    uint8_t n;

    for (n = 16; n; --n) {
        speed_now = speed;
        faster();
        street_step();
        hidden_pass();
    }
    for (n = 8; n; --n) {
        speed_now = speed;
        slower();
        hidden_pass();
    }
    street_low_clear();
}

/* --- the rider -------------------------------------------------------------*/

static void throw_paper(void)
{
    paper_t *p;

    if (safe || paper_n == PAPERS || !papers_left || --throw_wait)
        return;
    throw_wait = 6;
    p = papers + paper_n++;
    p->x = rider_x;
    p->y = rider_y + 12;
    p->speed = speed_now;
    papers_fly = 1;
    --papers_left;
    noise(0x200, 1);
}

/* To a side, by the speed. From the other side the bike is straight first. */
static void lean(uint8_t k)
{
    if (k & KEY_RIGHT) {
        rider_dx = speed;
        rider_sprite = pedal;
        return;
    }
    if (!(uint8_t)rider_sprite) {
        rider_dx = 0;
        rider_sprite = pedal + SPRITE_BYTES;
        return;
    }
    rider_dx = -(int8_t)speed;
    rider_sprite = pedal + 2 * SPRITE_BYTES;
}

static void rider_keys(void)
{
    uint8_t k = jump ? 0 : keys();

    if (k & KEY_FIRE)
        throw_paper();
    k &= 0x0F;
    if (k == KEY_RIGHT || k == (KEY_RIGHT | KEY_UP)) {
        if ((uint8_t)rider_sprite == 0x20) {
            rider_dx = 0;
            rider_sprite = pedal + SPRITE_BYTES;
        } else
            lean(KEY_RIGHT);
    } else if (k == KEY_LEFT || k == (KEY_LEFT | KEY_UP))
        lean(KEY_LEFT);
    if (k == KEY_UP || k == (KEY_RIGHT | KEY_UP) || k == (KEY_LEFT | KEY_UP))
        faster();
    if (k == KEY_DOWN)
        slower();
    else
        street_step();
}

/* --- the place of a hit ----------------------------------------------------*/

/* The flags of the house that has the last tile looked up. */
static uint8_t *house_here(void)
{
    if (houses_gone >= HOUSES)
        return houses + HOUSES - 1;
    if (houses_gone && cell_at < peek16(A_HOUSES + 3 * houses_gone))
        return houses + houses_gone - 1;
    return houses + houses_gone;
}

/* The corner of that tile on the screen, after this pass. */
static uint8_t here_x(void) { return (cell_x & 0xF8) - fine + speed_now; }
static uint8_t here_y(void) { return (cell_y & 0xF8) - fine + speed_now + 8; }

/* What the tile under the rider does. */
static void rider_tile(void)
{
    uint8_t t, *h;

    cell_x = rider_x + 0x16;
    cell_y = rider_y + 0x0B;
    hit_tile = t = look(cell_x, cell_y);
    if (t == 0x26) {
        if (training)
            return;
        street_overlay(here_x(), here_y(), 0xC0);
        COST(OVERLAY, 1);
        poke(cell_at, 0xC0);
        h = house_here();
        if (*h & HOUSE_WAS)
            *h &= ~HOUSE_HAS;
        else
            bonus_add(1, 0);
    } else if (in_list(t, A_KERB, L_KERB)) {
        if (training)
            return;
        rider_x += speed_now;
        noise(10, 10);
    } else if (t == 0x7E) {
        noise(100, 10);
        day_over = 2;
        crashed = 0;
        hit_tile = 0;
    } else if (in_list(t, A_RAMP, L_RAMP)) {
        if (course_edge >= 6 || jump)
            return;
        papers_full();
        safe = 10;
        jump = 7;
    } else if (in_list(t, on_course ? A_COURSE_PAPER : A_STOP_PAPER, on_course ? L_COURSE_RIDER : L_STOP_RIDER))
        crashed = 1;
}

/* --- the papers ------------------------------------------------------------*/

/* A picture stays in the street, with points for the bonus. */
static void broken(void)
{
    street_stamp(here_x(), here_y(), 36 * SPRITE_BYTES);
    COST(STAMP, 1);
    buzz(0x64);
    bonus_add(2, 5);
}

/* The hole of a window. It shows the next day; today there is an overlay. */
static void window_left(void)
{
    poke(cell_at, 0xDB);
    poke(cell_at + 1, 0xD8);
    poke(cell_at + 28, 0xD9);
    poke(cell_at + 29, 0xDC);
    poke(cell_at + 57, 0xDA);
    poke(cell_at - 28, 0xD7);
}

static void window_right(void)
{
    poke(cell_at, 0xDC);
    poke(cell_at - 1, 0xD9);
    poke(cell_at - 28, 0xD8);
    poke(cell_at - 29, 0xDB);
    poke(cell_at + 28, 0xDA);
    poke(cell_at - 57, 0xD7);
}

static void glass(void)
{
    street_overlay(here_x(), here_y(), 0xE7);
    COST(OVERLAY, 1);
}

static void subscriber_lost(void)
{
    *house_here() &= ~(HOUSE_HAS | HOUSE_DONE);
}

/* A house of a subscriber: its door, its box, its windows. */
static void paper_house(uint8_t t)
{
    uint8_t *h;

    if (t == 0x69) {
        h = house_here();
        if (!(*h & HOUSE_HAS))
            return;
        street_stamp(here_x(), here_y(), 34 * SPRITE_BYTES);
        COST(STAMP, 1);
        poke(cell_at, 0xBD);
        buzz(0x708);
        *house_here() |= HOUSE_DONE;
        score_add(2, 5);
    } else if (t == 0x1E) {
        window_left();
        glass();
        buzz(0x64);
        subscriber_lost();
    } else if (t == 0x20) {
        window_right();
        glass();
        subscriber_lost();
    } else if (in_list(t, A_DOORSTEP, L_DOORSTEP)) {
        h = house_here();
        if ((*h & (HOUSE_HAS | HOUSE_DONE)) != HOUSE_HAS)
            return;
        score_add(1, 0);
        buzz(0x3E8);
        *house_here() |= HOUSE_DONE;
    }
}

/* A window low down has 4 tiles. */
static void small_window(uint16_t a)
{
    poke(a, 0x9A);
    poke(a + 1, 0x99);
    poke(a + 28, 0x9B);
    poke(a + 29, 0x98);
    if (*house_here() & HOUSE_HAS) {
        glass();
        subscriber_lost();
    } else
        broken();
}

static void two_overlays(uint8_t right, uint8_t left)
{
    uint8_t x = here_x(), y = here_y();

    street_overlay(x, y, right);
    street_overlay(x - 8, y, left);
    COST(OVERLAY, 2);
    poke(cell_at, right);
}

/* Things that a paper breaks. */
static void paper_break(uint8_t t)
{
    if (on_course) {
        if (in_list(t, A_TARGETS, L_TARGETS)) {
            street_stamp(here_x(), here_y(), 36 * SPRITE_BYTES);
            COST(STAMP, 1);
            score_add(2, 5);
        }
        return;
    }
    switch (t) {
    case 0x5B:
    case 0x9E:
        window_left();
        broken();
        break;
    case 0x5C:
    case 0xA0:
        window_right();
        broken();
        break;
    case 0x1A:
        small_window(cell_at);
        break;
    case 0x19:
        small_window(cell_at - 1);
        break;
    case 0x4E:
        two_overlays(0xC5, 0xC3);
        bonus_add(2, 0);
        break;
    case 0x7D:
        street_overlay(here_x(), here_y(), 0xC7);
        COST(OVERLAY, 1);
        poke(cell_at, 0xC7);
        bonus_add(2, 5);
        break;
    case 0x89:
        two_overlays(0xBE, 0xBC);
        bonus_add(2, 5);
        break;
    }
}

/* A paper hits a thing, and flies no more. */
static uint8_t paper_thing(uint8_t x, uint8_t y)
{
    uint8_t n, hit = 0;
    thing_t *t = things;

    for (n = thing_n; n; --n, ++t)
        if (t->active && t->mode < 2 && t->sprite < 0x0D00
                && t->x < (uint8_t)(x + 7) && (uint8_t)(t->x + 23) >= x
                && t->y < (uint8_t)(y + 7) && (uint8_t)(t->y + 23) >= y) {
            t->mode += 2;
            hit = 1;
        }
    return hit;
}

/* Moves a paper. 0: it is gone. */
static uint8_t paper_move(paper_t *p)
{
    uint8_t x = p->x - 6, y, t;
    const uint8_t course = on_course;

    if (x < 7 || x >= 0xF5)
        return 0;
    p->x = x;
    y = p->y + (uint8_t)(p->speed - speed);
    if (y < 0x1C || y >= 0x78)
        return 0;
    p->y = y;
    if (things_on && paper_thing(x, y))
        return 0;
    t = look(x, y);
    if (!in_list(t, course ? A_COURSE_PAPER : A_STOP_PAPER, course ? L_COURSE_PAPER : L_STOP_PAPER))
        return 1;
    cell_x = x;
    cell_y = y;
    if (!course)
        paper_house(t);
    if (in_list(t, course ? A_TARGETS : A_BREAKS, course ? L_TARGETS : L_BREAKS))
        paper_break(t);
    if (!in_list(t, course ? A_COURSE_NO_MARK : A_NO_MARK, course ? L_COURSE_NO_MARK : L_NO_MARK)) {
        y -= 8;
        if (y >= 0x18)
            street_paper(x, y);
    }
    return 0;
}

static void papers_move(void)
{
    uint8_t n, k;
    paper_t *p = papers;

    for (n = paper_n; n; --n) {
        COST(LOOK, 1);
        if (paper_move(p)) {
            ++p;
            continue;
        }
        if (!--paper_n) {
            throw_wait = 1;
            papers_fly = 0;
            break;
        }
        for (k = (uint8_t)(p - papers); k != paper_n; ++k)
            papers[k] = papers[k + 1];
    }
}

static void rider_move(void)
{
    if (jump) {
        rider_y += 2;
        if (--jump)
            beep(1, 0x200 | (uint8_t)(rider_y << 1));
        else {
            safe = 0;
            rider_y = RIDER_Y;
        }
    } else {
        rider_dx = 0;
        rider_sprite = pedal + SPRITE_BYTES;
    }
    speed_now = speed;
    if (papers_fly)
        papers_move();
    rider_keys();
    rider_tile();
}

/* --- what comes the other way ----------------------------------------------*/

/* Something at x, y touches the rider. */
static uint8_t touches(uint8_t x, uint8_t y)
{
    uint8_t rx = rider_x + 7, ry = rider_y + 7;

    x += 7;
    y += 7;
    return x < (uint8_t)(rx + 13) && (uint8_t)(x + 13) >= rx && y < (uint8_t)(ry + 13) && (uint8_t)(y + 13) >= ry;
}

/* A thing that a paper hit: four passes, then it stays in the street. */
static void thing_hit(thing_t *t)
{
    uint8_t mode = t->mode;

    if (mode < 8) {
        t->mode = mode + 2;
        return;
    }
    if (t->sprite >> 8 == 7)
        mode = 9;
    if (mode == 9)
        t->sprite += SPRITE_BYTES;
    t->sprite += SPRITE_BYTES;
    t->active = 0;
    street_stamp(t->x, t->y, t->sprite);
    COST(STAMP, 1);
    noise(0x64, 0x5A);
    score_add(3, 2);
}

static void thing_move(thing_t *t)
{
    t->x += peek(t->script + 2) - speed_now;
    if (t->x < 6) {
        t->active = 0;
        return;
    }
    t->y += peek(t->script + 3) - speed_now;
    if (t->y < 6) {
        t->active = 0;
        return;
    }
    if (touches(t->x, t->y)) {
        if (t->sprite >> 8 == 0x11) {
            t->active = 0;
            papers_full();
        } else
            crashed = 1;
    }
    if (t->mode >= 2)
        thing_hit(t);
    if (!--t->left) {
        t->script += 4;
        if (peek(t->script) == 1)
            t->sprite += SPRITE_BYTES;
        t->left = peek(t->script + 1);
    }
}

static void things_move(void)
{
    uint8_t n, any = 0;
    thing_t *t = things;

    if (!things_on)
        return;
    for (n = thing_n; n; --n, ++t)
        if (t->active) {
            any = 1;
            thing_move(t);
        }
    if (!any)
        things_on = thing_n = 0;
}

static void pair_move(void)
{
    if (pair.state == PAIR_COMES) {
        pair.x1 -= speed_now + 1;
        pair.y1 -= speed_now + 1;
        if (pair.strips == 8) {
            pair.state = PAIR_NONE;
            pair.strips = 0;
            return;
        }
        pair.x2 -= speed_now + 1;
        pair.y2 -= speed_now + 1;
    } else {
        if (!pair.wait) {
            pair.x1 += 4 - speed_now;
            pair.x2 += 4 - speed_now;
        }
        pair.y1 -= speed_now;
        pair.y2 -= speed_now;
        if (pair.x2 >= 0xAF) {
            /* from the left again, later on the first days */
            pair.wait = (7 - day) << 1;
            pair.state = PAIR_WAITS;
            pair.x1 = 0;
            pair.x2 = 0x18;
            return;
        }
        if (pair.strips == 0x16) {
            pair.state = PAIR_NONE;
            pair.strips = 0;
            return;
        }
    }
    if (touches(pair.x1, pair.y1) || touches(pair.x2, pair.y2))
        crashed = 1;
    if (pair.state != PAIR_COMES) {
        if (pair.wait)
            --pair.wait;
        else
            pair.state = PAIR_DRIVES;
    }
}

/* --- a crash ---------------------------------------------------------------*/

/* The rider falls in the course: the day is over. */
static void course_fall(void)
{
    if (in_list(hit_tile, A_WATER, L_WATER))
        crash_show(38 * SPRITE_BYTES, rider_y + 16);
    else
        crash_show(37 * SPRITE_BYTES, rider_y);
    rest(PAUSE);
    day_over = 1;
    crashed = 0;
    hit_tile = 0;
}

static uint8_t crash(void)
{
    uint8_t n;

    crash_show(37 * SPRITE_BYTES, rider_y);
    rest(PAUSE);
    crash_show(6 * SPRITE_BYTES, rider_y);
    rest(PAUSE);
    crash_show(0, 0);
    tune(A_TUNE_CRASH);
    ticker(1);
    pair.state = PAIR_NONE;
    pair.strips = 0;
    if (!--lives)
        return PASS_CRASH;
    rider_reset();
    for (n = 4; n; --n) {
        speed_now = speed;
        slower();
        hidden_pass();
    }
    safe = 5;
    return 0;
}

/* --- a pass ----------------------------------------------------------------*/

static void rider_place(void)
{
    rider_x += rider_dx;
    if (rider_x < X_LEFT)
        rider_x = X_LEFT;
    else if (rider_x >= X_RIGHT)
        rider_x = X_RIGHT;
    if (rider_x >= X_ROAD && training)
        crashed = hit_tile = 1;
}

/* The original moves the bits of each picture to its pixel, so a picture between
 * two bytes takes longer. */
static void draw_cost(void)
{
    uint8_t n, shift = rider_x & 7;

    if (things_on)
        COST(SLOT, thing_n);
    for (n = 0; n != thing_n; ++n)
        if (things[n].active) {
            COST(THING, 1);
            if (things[n].x < 0xC7)
                shift += things[n].x & 7;
        }
    if (pair.state) {
        COST(PAIR, 1);
        shift += (pair.x1 & 7) + (pair.x2 & 7);
    }
    COST(SHIFT, shift);
    if (papers_fly) {
        COST(PAPER, paper_n);
        shift = 0;
        for (n = 0; n != paper_n; ++n)
            shift += papers[n].x & 7;
        COST(PAPER_SHIFT, shift);
    }
}

uint8_t pass(void)
{
    uint8_t r = 0;

    rider_move();
    things_move();
    if (pair.state)
        pair_move();
    if (course_edge < 5) {
        if (!digits_take(timer)) {
            day_over = 1;
            crashed = 0;
            hit_tile = 0;
        }
        COST(DIGITS, 1);
    }
    if (safe) {
        day_over = 0;
        crashed = 0;
    } else if (crashed == 1) {
        if (training)
            course_fall();
        else {
            r = crash();
            if (r)
                return r;
        }
    }
    if (day_over) {
        if (course_edge >= 6)
            day_over = 0;
        else
            return PASS_DAY;
    }
    pass_end();
    return 0;
}

void pass_end(void)
{
    rider_place();
    pulse ^= 1;
    pass_done();
    draw_cost();
    COST(PASS, 1);
    if (papers_fly)
        paper_turn = paper_turn ? paper_turn - 1 : 3;
}
