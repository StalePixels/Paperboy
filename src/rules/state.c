/* The state of the game. It is in main memory, for the drawing and the tests. */
#include "rules/rules.h"

uint8_t rider_x, rider_y;
int8_t rider_dx;
uint16_t rider_sprite, pedal;
uint8_t jump;
uint8_t speed, speed_now;
uint8_t fine;
uint8_t crashed, safe;
uint8_t hit_tile;

paper_t papers[PAPERS];
uint8_t paper_n, papers_left, throw_wait, paper_turn, papers_fly;

thing_t things[THINGS];
uint8_t thing_n, things_on;
uint16_t thing_plan;
pair_t pair;

uint8_t lives, day;
uint8_t score[6], bonus[6], timer[6];
uint8_t houses[HOUSES];
uint8_t houses_gone;

uint8_t pulse;
uint8_t training, on_course, course_wait, course_edge;
uint8_t day_over;
uint16_t map_at;
uint8_t controls;

uint16_t cost;
