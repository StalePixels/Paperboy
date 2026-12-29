/* Addresses of the original that the rules read. docs/map.md has what is there. */
#ifndef ADDRESSES_H
#define ADDRESSES_H

#define A_STREET        0x8CD0  /* the first strip of the street */
#define A_TRAINING      0xA2E7  /* the way to the course */
#define A_COURSE        0x5F34
#define A_REPAIR        0x8CBA  /* the part of the map that a day changes */
#define L_REPAIR        0x2E1C
#define A_ROW_LOW       0x7E40  /* 29 x n */
#define A_ROW_HIGH      0x7E50
#define A_RIDER         0x7EC8  /* start values */
#define A_GAME          0x7EDB
#define A_DAY           0x7EE3
#define A_HOUSES        0xD417
#define A_PLAN          0xCE1C  /* the things: a table of 10 addresses */
#define A_FADE          0xD1E9  /* tiles that a house with no paper has darker */
#define L_FADE          27
#define A_WHOLE         0xCA34  /* broken windows, and whole ones 11 further */
#define A_WHOLE_DARK    0xCA4A
#define L_WHOLE         10

/* Lists of tiles. */
#define A_STOP_PAPER    0x7E60  /* the street: a paper stops, or the rider falls */
#define L_STOP_PAPER    0x49
#define L_STOP_RIDER    0x54
#define A_COURSE_PAPER  0x7EFC
#define L_COURSE_PAPER  15
#define L_COURSE_RIDER  31
#define A_NO_MARK       0xCCB5  /* the paper leaves nothing there */
#define L_NO_MARK       7
#define A_COURSE_NO_MARK 0xCCBC
#define L_COURSE_NO_MARK 3
#define A_BREAKS        0xCCBF
#define L_BREAKS        14
#define A_TARGETS       0xCCCD
#define L_TARGETS       4
#define A_DOORSTEP      0xCCD1
#define L_DOORSTEP      8
#define A_WATER         0xCCD9
#define L_WATER         3
#define A_KERB          0xCCDC
#define L_KERB          6
#define A_RAMP          0xCCE2
#define L_RAMP          2

#define T_CAR_FRONT     0x0F30
#define T_CAR_SIDE      0x0E10
#define A_TUNE_START    0x7390
#define A_TUNE_SCORES   0x73DB
#define A_TUNE_CRASH    0x7405
#define A_TUNE_END      0x742C

#endif
