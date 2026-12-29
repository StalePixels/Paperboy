/* Bank view: the picture. It reads the state of the rules and changes none.
 *
 * Layer 2 has two buffers. In the street one of them is hidden: for each frame
 * the window is copied to it from the ring, and each part of the panel that has
 * changed since this buffer was drawn last is drawn again. The full screens are
 * drawn on the hidden buffer, and changes go on the one that shows. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "game/machine.h"
#include "game/pages.h"
#include "view/ramps.h"
#include "spooge.h"

#define WIN_X 8                 /* the window on the screen */
#define WIN_Y 64
#define WIN_W 176
#define WIN_H 120

/* --- view.c ----------------------------------------------------------------*/

/* A place on its way: 16 units a pixel. */
typedef struct { int16_t at, to, step; } slide_t;
void slide_set(slide_t *s, int16_t to);
void slide_by(slide_t *s, int16_t to, int8_t d, uint8_t n);  /* it comes from `d` before, in n frames */
void slide(slide_t *s);

extern uint8_t hidden_page;     /* the first page of the buffer to draw in */
extern uint8_t buffer_no;          /* its number */
extern const uint16_t title_cycle[8];  /* the colours of the headline */
extern uint8_t in_street;       /* the street shows, and not a full screen */

/* Maps the row y of the buffer in WIN_TO, and gives its address. */
uint8_t *screen_row(uint8_t y);
void flip(void);                /* shows the buffer */
void draw_hidden(void);         /* the buffer to draw in is the one that does not show */
void pictures(uint8_t n);       /* n pictures, with no time of the original */
void page_fill(uint8_t page, uint8_t v);
void screen_fill(uint8_t v);

/* --- street.c --------------------------------------------------------------*/

void street_begin(void);        /* once */
void street_pass(uint8_t n);
void street_make(void);
void street_do(view_t *v);

/* --- panel.c ---------------------------------------------------------------*/

void panel_begin(void);         /* all of the panel, in both buffers */
void panel_make(void);
void ticker_run(uint8_t which);

/* A character of the original's font, over what is there. The colours go from
 * `ramp` on, one for each row. */
void letter(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp);
/* A text to its 0xFF. A tall text has its lower half 1 further. */
void text(uint8_t x, uint8_t y, uint16_t address, uint8_t ramp);
void text_tall(uint8_t x, uint8_t y, uint16_t address, uint8_t ramp);
void digits_draw(uint8_t x, uint8_t y, const uint8_t *d, uint8_t ramp);

/* --- screens.c -------------------------------------------------------------*/

void title_run(uint8_t *start);
void results_draw(void);
void results_do(uint8_t what, uint8_t n);
void results_say(uint8_t what);
void wipe(void);
void scores_draw(uint8_t place);
void scores_hold(void);

/* --- sprites.c -------------------------------------------------------------*/

void sprites_start(void);
void sprites_pass(uint8_t n);
void sprites_crash(uint16_t sprite, uint8_t y);
void sprites_make(void);
void sprites_show(void);
void sprites_none(void);
void sprites_logo(uint8_t on);  /* in the border */

/* --- window.asm ------------------------------------------------------------*/

/* Prepares the DMA for run_copy. */
void run_ready(void) __preserves_regs(d,e,iyl,iyh);

/* rows rows of pixels to x = run_to_x, from a raster of 256 a row that joins at
 * its sides. The rows are in one page each way. */
extern uint8_t run_from_x, run_from_y, run_to_x, run_to_y, run_rows, run_first, run_second;
void run_copy(void) __preserves_regs(iyl,iyh);

#endif
