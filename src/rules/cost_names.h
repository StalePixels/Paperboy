/* The parts of the original's work that have a time. */
#ifndef COST_NAMES_H
#define COST_NAMES_H

#define COST_NAMES(X) \
    X(PASS) X(MOVE1) X(MOVE2) X(MOVE4) X(STRIP) X(PAPER) X(PAPER_SHIFT) X(THING) X(SLOT) X(SHIFT) \
    X(PAIR) X(DIGITS) X(STAMP) X(OVERLAY) X(LOOK)
#define X(name) N_##name,
enum { COST_NAMES(X) N_PAY, N_HIDDEN, N_SOUND, N_COUNT };
#undef X

#endif
