/* Main memory: the clock, the keys, the sound, the bytes of the original, and
 * the way into the bank of the drawing. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* An address as a pointer. sdcc knows a constant one as null, and warns. */
#define AT(address) ((uint8_t *)(uint16_t)(address))

/* --- start.c ---------------------------------------------------------------*/

/* From the end of the start-up to the start of the game. */
void game_load(void);
extern uint8_t noise_runs[256];         /* bit 4 of the first 512 bytes of a 48K Spectrum's ROM:
                                         * how many are alike, one row after the other. 0 at the end */
extern uint8_t noise_first;             /* the bit of the first row */

/* --- machine.c -------------------------------------------------------------*/

void noise_prepare(void);               /* once, when noise_runs is there */

/* The interrupts. */
void machine_on(void);

extern volatile uint8_t frames;         /* counts in the interrupt */
extern uint8_t seen;                    /* the frames that the game has let go by. Set it
                                         * to `frames` after a wait of another kind. */
extern uint8_t sixty;                   /* the video runs at 60 Hz */

/* What a test reads: pictures shown, and frames that had none. */
extern uint16_t shown, missed;

/* The ring of the notes: 256 low bytes of ticks, 256 high, then edges. Until the
 * sound starts it is free. */
extern uint8_t notes[1024];

/* What the drawing does. */
enum {
    V_START,                            /* once */
    V_MAKE,                             /* the next picture, in the hidden buffer */
    V_SHOW,                             /* show it; the beam is above the window */
    V_PASS,                             /* n: frames for the way to the new places */
    V_MOVE, V_STRIP, V_EDGE, V_BLACK, V_CLEAR, V_LOW_CLEAR, V_TILES, V_OVERLAY, V_STAMP, V_PAPER,
    V_CRASH, V_TICKER, V_PANEL, V_RESULTS, V_MARK, V_TEXT, V_WIPE, V_SCORES, V_SCORES_WAIT, V_TITLE
};
typedef struct { uint8_t what, x, y; uint16_t n; } view_t;
void view(uint8_t what, uint16_t n);
void view_at(uint8_t what, uint8_t x, uint8_t y, uint16_t n);
void *view_entry(void *v);              /* in bank view */

/* White noise of the ROM's kind on the speaker, for n x 164 T-states. */
void hiss(uint16_t n);

/* 8 rows of 8 pixels, to a raster of 256 pixels a row (ring.asm). */
void ring_copy(uint8_t *to, const uint8_t *from) __z88dk_callee __preserves_regs(iyl,iyh);

#endif
