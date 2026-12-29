/* The rules of the game. They change the state and never draw. With HOST they
 * compile on a PC, where test/rules compares them with the original.
 *
 * Places on the screen are those of the original: x from the left of the play
 * area, y upwards, with 24 for the bottom line. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the state (state.c, main memory) --------------------------------------*/

#define KEY_RIGHT 0x01
#define KEY_LEFT  0x02
#define KEY_DOWN  0x04
#define KEY_UP    0x08
#define KEY_FIRE  0x10

/* Pictures of 24 x 24 pixels are 144 bytes. A picture is its offset from the
 * first one, as in the original's tables. */
#define SPRITE_BYTES 144

#define PAPERS 4
typedef struct { uint8_t x, y, speed; } paper_t;

/* A thing that moves by a script. */
#define THINGS 2
typedef struct {
    uint16_t script;            /* an address: more pictures, passes, dx, dy */
    uint8_t active, x, y;
    uint16_t sprite;
    uint8_t mode;               /* 0; 1 has two pictures; from 2 on it is hit */
    uint8_t left;               /* passes of this step of the script */
} thing_t;

/* A pair of pictures side by side: a car, or the thing at the crossing. */
#define PAIR_NONE  0
#define PAIR_COMES 1            /* down the street */
#define PAIR_DRIVES 2           /* across */
#define PAIR_WAITS 3
typedef struct {
    uint8_t state, x1, y1, x2, y2;
    uint8_t strips;             /* since it came */
    uint8_t wait;
    uint16_t sprite;
} pair_t;

#define HOUSES 20
#define HOUSE_CAN     0x01      /* it can have the paper */
#define HOUSE_DONE    0x20      /* it got today's */
#define HOUSE_WAS     0x40      /* a subscriber this morning */
#define HOUSE_HAS     0x80      /* a subscriber */

extern uint8_t rider_x, rider_y;
extern int8_t rider_dx;
extern uint16_t rider_sprite, pedal;
extern uint8_t jump;
extern uint8_t speed, speed_now;        /* the next pass's; this pass's. 1, 2 or 4 */
extern uint8_t fine;                    /* pixels since the last strip, 1 to 8 */
extern uint8_t crashed, safe;           /* safe: strips with no crash and no throw */
extern uint8_t hit_tile;                /* the tile under the rider */

extern paper_t papers[PAPERS];
extern uint8_t paper_n, papers_left, throw_wait, paper_turn, papers_fly;

extern thing_t things[THINGS];
extern uint8_t thing_n, things_on;
extern uint16_t thing_plan;             /* an address in the list of what comes */
extern pair_t pair;

extern uint8_t lives, day;
extern uint8_t score[6], bonus[6], timer[6];
extern uint8_t houses[HOUSES];
extern uint8_t houses_gone;             /* houses that the street has passed: the next one */

extern uint8_t pulse;                   /* 1: a thing of mode 1 shows its second picture */
extern uint8_t training, on_course, course_wait, course_edge;
extern uint8_t day_over;                /* 1; 2 with the timer's points */
extern uint16_t map_at;                 /* the next strip of the map */
extern uint8_t controls;                /* 0 to 3: keyboard, Sinclair, cursor, Kempston */

/* --- time ------------------------------------------------------------------*/

/* The original's time in units of 8 T-states. COST(NAME, n) adds n times the
 * time C_NAME of cost.h. test/rules finds these times from the original. */
extern uint16_t cost;
#ifdef HOST
#include "cost_names.h"
void count(int name, uint32_t n);
#define COST(name, n) count(N_##name, n)
#else
#include "cost.h"
#define COST(name, n) (cost += C_##name * (uint16_t)(n))
#endif

/* --- what the rules ask for ------------------------------------------------*/

/* The original's memory: the street, the tables and the texts. */
uint8_t peek(uint16_t address);
uint16_t peek16(uint16_t address);
void poke(uint16_t address, uint8_t v);
/* Is the tile one of the n at `list`? */
uint8_t in_list(uint8_t tile, uint16_t list, uint8_t n);

/* Lets the time in `cost` go by, with a picture for each frame. */
void spend(void);
/* Waits for n x 1024 T-states. */
void rest(uint16_t n);
#define PAUSE 1799              /* half a second: the rider lies there */
uint8_t keys(void);
/* A number for a choice that the player cannot foresee. */
uint8_t chance(void);

/* Sounds: the ROM's beeper, the bits of the ROM, and a buzz of n waves. Their
 * time goes to `cost`. */
void beep(uint16_t de, uint16_t hl);
void noise(uint16_t n, uint8_t delay);
void buzz(uint16_t n);
void tune(uint16_t address);

/* The street. */
void street_move(uint8_t n);            /* n pixels to the left and down */
void street_strip(void);                /* the strip at map_at comes */
void street_edge(uint8_t top);          /* the course's right side */
void street_black(uint8_t n);           /* n cells at the bottom right */
void street_clear(void);                /* a new day */
void street_low_clear(void);            /* the bottom 6 rows */
void street_tiles(uint8_t course);      /* the set of tiles from now on */
void street_overlay(uint8_t x, uint8_t y, uint8_t tile);
void street_stamp(uint8_t x, uint8_t y, uint16_t sprite);
void street_paper(uint8_t x, uint8_t y);

/* The end of a pass: what the state shows from now on. */
void pass_done(void);
/* The rider as a picture of the crash. 0: none */
void crash_show(uint16_t sprite, uint8_t y);

void ticker(uint8_t which);     /* 0 the day, 1 a crash, 3 the end, 4 fired, 5 a thanks */

void screen_panel(void);
void screen_results(void);      /* the street with its houses */
void results_mark(uint8_t what, uint8_t n);
void results_text(uint8_t what);
#define MARK_LOST     0         /* the house flashes */
#define MARK_NEW      1         /* it comes back */
#define MARK_250      2
#define MARK_500      3
#define MARK_PAID     4
#define TEXT_CANCELLED 0
#define TEXT_PERFECT   1
#define TEXT_NEW       2
void screen_wipe(void);
void scores_new(uint8_t place); /* the high scores, and a name to put in; 10: none */

/* The title and the controls. 0: its time is over. */
uint8_t title(void);
/* The rainbow in the border, until SPACE. */
void scores_wait(void);

/* --- rules.c ---------------------------------------------------------------*/

void rider_reset(void);
void day_reset(void);
void map_repair(void);
void street_start(void);
void papers_full(void);
void digits_add(uint8_t *digits, uint8_t hundreds, uint8_t tens);
uint8_t digits_take(uint8_t *digits);
void score_add(uint8_t hundreds, uint8_t tens);
void slower(void);
/* A pass. 0: go on. */
#define PASS_CRASH 1
#define PASS_DAY   2
uint8_t pass(void);
void pass_end(void);            /* the rest of a pass that ended a day */

/* --- houses.c --------------------------------------------------------------*/

void houses_reset(void);
void houses_windows(void);
void houses_colour(uint8_t n, uint8_t dark);
void houses_lost(void);         /* those that lost the paper get dark */
uint8_t houses_results(void);   /* 0: nobody got a paper */

/* --- flow.c ----------------------------------------------------------------*/

void *game_run(void);
void game(void);
void high_scores(void);

#endif
