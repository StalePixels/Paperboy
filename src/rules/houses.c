/* The houses: who has the paper, and what the day did to them. */
#include "rules/rules.h"
#include "rules/addresses.h"

/* A house's tiles go from its address to a marker. */
static uint8_t marker(uint8_t v)
{
    return v == 0x12 || v == 0x34;
}

static uint16_t first_tile(uint8_t n)
{
    return peek16(A_HOUSES + 3 * n) + 1;
}

/* New glass in the windows. A house with no paper has dark ones. */
static void windows(uint8_t n, uint16_t table)
{
    uint16_t a = first_tile(n);
    uint8_t v, k;

    for (; v = peek(a), !marker(v); ++a)
        for (k = 0; k != L_WHOLE; ++k)
            if (peek(table + k) == v) {
                poke(a, peek(table + k + 11));
                break;
            }
}

void houses_windows(void)
{
    uint8_t n;

    windows(0, A_WHOLE);
    for (n = 0; n != HOUSES; ++n)
        windows(n, houses[n] & HOUSE_HAS ? A_WHOLE : A_WHOLE_DARK);
}

/* The other colours of a house: 0x80 more for a tile of the list. */
static void colour(uint8_t n, uint8_t from, uint8_t add)
{
    uint16_t a = first_tile(n);
    uint8_t v, k;

    for (; v = peek(a), !marker(v); ++a)
        for (k = 0; k != L_FADE; ++k)
            if (peek(A_FADE + k) == (uint8_t)(v - from)) {
                poke(a, v + add);
                break;
            }
}

static void house_back(uint8_t n)
{
    windows(n, A_WHOLE);
    colour(n, 0x80, 0x80);
}

/* A new game: each house that can have the paper has it. */
void houses_reset(void)
{
    uint8_t n;

    for (n = 0; n != HOUSES; ++n)
        if (houses[n] & HOUSE_CAN) {
            houses[n] = HOUSE_HAS | HOUSE_WAS | HOUSE_CAN;
            house_back(n);
        } else
            houses[n] = 0;
}

void houses_lost(void)
{
    uint8_t n;

    for (n = 0; n != HOUSES; ++n)
        if ((houses[n] & (HOUSE_WAS | HOUSE_CAN)) == HOUSE_CAN)
            colour(n, 0, 0x80);
}

/* Points for each house that got its paper. */
static void houses_pay(uint8_t hundreds, uint8_t tens)
{
    uint8_t n;

    rest(1016);
    for (n = 0; n != HOUSES; ++n)
        if (houses[n] & HOUSE_DONE) {
            score_add(hundreds, tens);
            results_mark(MARK_PAID, n);
        }
}

uint8_t houses_results(void)
{
    uint8_t n, any = 0, lost = 0;

    screen_wipe();
    for (n = 0; n != HOUSES; ++n)
        any |= houses[n];
    if (!(any & HOUSE_DONE))
        return 0;
    screen_results();
    for (n = 0; n != HOUSES; ++n) {
        if (houses[n] & HOUSE_DONE)
            houses[n] |= HOUSE_HAS;
        else
            houses[n] &= ~HOUSE_HAS;
        if (houses[n] & HOUSE_WAS && !(houses[n] & HOUSE_HAS))
            lost = 1;
    }
    for (n = 0; n != HOUSES; ++n)
        if ((houses[n] & (HOUSE_WAS | HOUSE_DONE)) == (HOUSE_WAS | HOUSE_DONE))
            results_mark(MARK_250, n);
    rest(3 * 1155);
    if (lost) {
        results_text(TEXT_CANCELLED);
        for (n = 0; n != HOUSES; ++n)
            if (houses[n] & HOUSE_WAS && !(houses[n] & HOUSE_HAS))
                results_mark(MARK_LOST, n);
        houses_pay(2, 5);
    } else {
        results_text(TEXT_PERFECT);
        for (n = 0; n != HOUSES; ++n)
            if (!(houses[n] & HOUSE_HAS) && houses[n] & HOUSE_CAN) {
                house_back(n);
                results_text(TEXT_NEW);
                results_mark(MARK_NEW, n);
                houses[n] |= HOUSE_HAS | HOUSE_WAS;
                break;
            }
        for (n = 0; n != HOUSES; ++n)
            if (houses[n] & HOUSE_DONE)
                results_mark(MARK_500, n);
        houses_pay(5, 0);
    }
    for (n = 0; n != HOUSES; ++n) {
        houses[n] &= ~(HOUSE_DONE | HOUSE_WAS);
        if (houses[n] & HOUSE_HAS)
            houses[n] |= HOUSE_WAS;
    }
    rest(3 * 1155);
    return 1;
}
