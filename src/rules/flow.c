/* From the title to the high scores. */
#include "rules/rules.h"
#include "rules/addresses.h"

#define DAYS 7

/* The points of a row of digits go to the score, ten at a time. */
static void digits_pay(uint8_t *digits)
{
    while (digits_take(digits)) {
        COST(PAY, 1);
        score_add(0, 1);
        spend();
    }
}

static void day_start(void)
{
    screen_panel();
    day_reset();
    street_clear();
    rider_reset();
    street_tiles(0);
    map_repair();
    street_start();
    ticker(0);
}

static void game_over(void)
{
    street_clear();
    papers_full();
    high_scores();
}

/* 0: the game is over. */
static uint8_t day_end(void)
{
    uint8_t n;

    if (day_over == 2)
        digits_pay(timer);
    digits_pay(bonus);
    if (day == DAYS - 1) {
        ticker(5);
        for (n = 6 * lives; n; --n)
            score_add(5, 0);
    }
    rest(PAUSE);
    if (!houses_results()) {
        screen_panel();
        ticker(4);
        houses_lost();
        return 0;
    }
    houses_lost();
    if (++day == DAYS)
        return 0;
    day_start();
    if (day & 2 && lives < 4) {
        ++lives;
    }
    return 1;
}

void game(void)
{
    uint8_t r;

    tune(A_TUNE_START);
    houses_reset();
    houses_windows();
    lives = peek(A_GAME);
    day = peek(A_GAME + 1);
    for (r = 0; r != 6; ++r)
        score[r] = 0;
    day_start();
    for (;;) {
        r = pass();
        if (r == PASS_CRASH) {
            tune(A_TUNE_END);
            ticker(3);
            break;
        }
        if (r == PASS_DAY) {
            if (!day_end())
                break;
            pass_end();
        }
        spend();
    }
    game_over();
}

/* --- the high scores -------------------------------------------------------*/

/* Ten records, the lowest first: 3 letters, 6 digits. */
#define A_SCORES 0xE668
#define SCORE_RECORD 9

/* The place of the score, 0 the first. 10: it has none. */
static uint8_t score_place(void)
{
    uint8_t place, n, v;
    uint16_t a = A_SCORES + 3;

    for (place = 10; place; --place, a += SCORE_RECORD) {
        for (n = 0; n != 6; ++n) {
            v = peek(a + n);
            if (v != score[n])
                break;
        }
        if (n == 6 || v > score[n])
            break;
    }
    return place;
}

void high_scores(void)
{
    uint8_t place = score_place(), n;
    uint16_t a = A_SCORES, k;

    if (place != 10) {
        /* the lowest one goes */
        for (k = (uint16_t)(9 - place) * SCORE_RECORD; k; --k, ++a)
            poke(a, peek(a + SCORE_RECORD));
        for (n = 0; n != 6; ++n)
            poke(a + 3 + n, score[n]);
    }
    scores_new(place);
    for (n = 0; n != 6; ++n)
        score[n] = 0;
    scores_wait();
}

void *game_run(void)
{
    for (;;) {
        /* the high scores come in turn with the title */
        while (!title()) {
            screen_wipe();
            high_scores();
        }
        game();
    }
}
