# The original: where everything is and how it works

The original is `PAPERBOY.TAP`, 51430 bytes. `tools/map/items.py` has every item with its place in the file and writes `tools/map/map.json`; `tools/map/check.py` decodes them all. This page has the meaning and the rules.

Addresses are those of the running game. The tape loads two blocks: 48616 bytes to 0x4000 and 1000 bytes to 0xFDE8, of which 536 fit below 0x10000. So the place in the file is 1809 + (address - 0x4000) below 0xFDE8, and 50429 + (address - 0xFDE8) from there on. Nothing is scrambled. The loader jumps to 0xBAE3.

## The picture

The game draws in a buffer at 0x8000 with 25 bytes a row, and **row 0 is the bottom line**. After each pass 120 rows of 22 bytes go to the screen, x 8 to 183 and y 64 to 183. So tiles and sprites have their bottom row first.

In the rules y counts upwards, and 24 is the bottom line. Sprites show only from y 25 to 143.

| What | Address | Format |
|---|---|---|
| tiles of the street | 0xF600 | 256 of 8 bytes, bottom row first |
| tiles of the course | 0x5B1E | 128 of 8 bytes, bottom row first |
| sprites | 0x6850 | 24 x 24, 144 bytes each: 72 of pixels, 72 of an AND mask, bottom row first. A sprite's number is its offset / 144. Numbers 20 to 22 are the tunes |
| the flying paper | 0xE9B2 | 4 turns of 8 bytes of pixels and 8 of mask |
| letters | 0xED01 + 8c | top row first. Letters from c = 0x21, digits from 0x3B. A tall letter is two characters: 0x51 + 2n above and 0x52 + 2n below |
| the panel | 0x8000 | packed, 6912 bytes of screen. The buffer goes over it after the start |
| the title | 0xD63C | packed, 6144 bytes of pixels |

A packed screen is its bytes, but after each 0 comes a byte with the number of further zeros.

A mark in the street, such as a dented can, is tile n over the picture with tile n + 1 as its mask, for n = 0xBC, 0xBE, 0xC0, 0xC3, 0xC5, 0xC7 and 0xE7.

## The street

The world moves to the left and down at the same time, 1, 2 or 4 pixels in each pass. Each 8 pixels a strip of 29 tiles comes in: 23 for the row above the window, from right to left, and 6 for the column at its right, from the top. With P the address of the tile in column 22 of the row:

- column c of the row is at P - (22 - c)
- the tile j rows lower in column 22 is at P - 28j, j = 1 to 6. It belongs to earlier strips
- below these the column is black: the road

P then grows by 29. The street starts at 0x8CD0, the way to the course at 0xA2E7, and the course at 0x5F34. The first strips of a day and of the course take their right column from the bytes in front of the map, which show as a small piece of rubbish at the bottom.

The tile at P + 35, with the new P, is a marker:

| Tile | Meaning |
|---|---|
| 0x12, 0x34 | the next house |
| 0xFD | the street ends and the course comes |
| 0xFE, 0xFF | the next thing of the plan |
| 0xEB | a car comes down the street |
| 0xEC | a car crosses, not on the course |

The tile under a point (x, y): row = 19 - (y >> 3), n = (x >> 3) + row. From n = 31 on there is none, and the result is 0. Otherwise it is at P - T(row) + n + 5, where T(row) = 29 x row comes from the bytes at 0x7E40 (low) and 0x7E50 (high). These have 16 entries. For rows from 16 on, so y below 32, the original reads what comes after the table and finds a wrong tile. The program does the same.

The rules change tiles of the map. A changed tile shows the next time that it comes into the window, which is on the next day.

## Time

The game has no clock. A pass takes as long as its work: about 0.08 seconds, so 12 pictures in a second. `src/rules/cost.h` has the time of each part. `test/rules/rules.py --fit` finds these times by least squares from thousands of passes.

## A pass

1. The rider: jump or controls, papers, the street moves, the tile under him.
2. The things, then the car.
3. On the course: the timer.
4. A crash, or the end of a day.
5. The rider goes to his new x, and all is drawn.

### The rider

He starts at x = 100, y = 48. The controls give a number: right 1, left 2, down 4, up 8, fire 16. Port 0x1F has them for Kempston, and tables of a half row and a bit at 0xBD33, 0xBD3D and 0xBD47 for the keyboard, Sinclair and cursor.

- Right or left, alone or with up: he moves by the speed at the end of the pass. x stays from 5 to 148.
- Up: the other pedal, and the next speed: from 1 to 2 when `fine` is 2 or 4, from 2 to 4 when it is 4. `fine` is the number of pixels since the last strip, 1 to 8.
- Down: from 4 to 2 when `fine` is 2 or 4, from 2 to 1 always.
- Fire: a paper, on every sixth pass that fire is down and at once after a time with no paper in the air. At most 4 fly.

The point under him is (x + 22, y + 11). What its tile does:

| Tile | In the street | On the course |
|---|---|---|
| 0x26 | the flowers are flat: 100 for the bonus, but a subscriber is lost | nothing |
| the 6 at 0xCCDC | the kerb pushes him to the right by the speed | nothing |
| 0x7E | | the finish |
| 0x54, 0x55 | | a ramp: he jumps for 7 passes, 2 pixels higher in each, and has 10 papers again |
| the 84 at 0x7E60, on the course the 31 at 0x7EFC | he falls | he falls |

On the course he also falls when x is 130 or more.

### The papers

A paper starts at (x, y + 12) of the rider and moves 6 to the left in a pass. In y it moves by the speed at the throw less the speed now. It ends at x < 7 or y outside 28 to 119, when it hits a thing, and on the first 73 tiles of the list at 0x7E60 (15 of the list at 0x7EFC on the course). Unless the tile is in the list at 0xCCB5 (7, on the course the 3 at 0xCCBC), the paper then stays there on the ground, 8 lower.

| Tile | What happens at a subscriber's house | At another |
|---|---|---|
| 0x69, the box | 250 points, a coin, delivered | nothing |
| the 8 at 0xCCD1, the door | 100 points, delivered, once for each house | nothing |
| 0x1E, 0x20, a window at the side | broken, and the subscriber is lost | the same |
| 0x19, 0x1A, a window in front | broken, and the subscriber is lost | 250 for the bonus |
| 0x5B, 0x5C, 0x9E, 0xA0, dark windows | | 250 for the bonus |
| 0x4E, a can | 200 for the bonus | the same |
| 0x7D, 0x89, a stone and a bird bath | 250 for the bonus | the same |

On the course the 4 tiles at 0xCCCD are targets: 250 points.

The house is the last one whose address, in the table at 0xD417, is not after the tile, of the current one and the one before it.

### Things

The plan is a list of bytes at 0xCDEC. The low 3 bits are the first day that has the thing, 0 for the first, and the high 4 bits its kind. At most 2 are there. The table at 0xCE1C has for each kind: x, the offset of its picture (2 bytes), its mode, and a script of steps with 4 bytes: 1 for the next picture, passes, dx, dy. They start at y = 177 and also move with the street.

A thing of mode 1 has two pictures in turn. A paper turns the things with a picture below number 24 to mode + 2. They show ZAP, count up by 2 in each pass, and from 8 on lie in the street as their next picture, or the one after it for mode 1 and the tyre. That gives 320 points.

Two pictures touch when they are less than 13 apart both ways, with 13 itself on the left and below. The parcel, number 31, gives 10 papers. Everything else is a crash.

### Cars

The one that comes down the street moves by the speed + 1 to the left and down, for 8 strips. The one that crosses moves 4 to the right in a pass, first waits 2 passes, and starts again from the left after (7 - day) x 2 passes. It goes after 22 strips.

### The course

After the last house 14 strips narrow the way, then the course comes with its own tiles. The timer starts at 299 and goes down by 1 in each pass from the moment when the way has 4 rows. At 0 the day is over. So it is after a fall. At the finish what is left of the timer goes to the score too.

### A crash

The word OUCH, the rider on the ground, a tune, a text. Things and papers go, he is back at his start with 10 papers, and for 5 strips nothing can happen to him. The game has 5 lives.

## A day

20 houses. Those with bit 0 of the flags at 0xD419 can have the paper, and all of them have it at the start of a game. A house with no paper is dark: 27 tiles, listed at 0xD1E9, have a dark one 0x80 further.

At the end of a day the bonus goes to the score. With no paper delivered the game is over. A subscriber with no paper, or with a broken window, is lost. Each delivery gives 250. When all have their paper, each gives 500, and one house comes back. After the days 2, 3 and 6 there is one more life, up to 4. After the seventh day each life gives 3000 and the game ends.

## Sound

All sound is the speaker.

- **Tunes**: records of 3 bytes, the note and the length, up to 0xFF. The table at 0x7477 has the period of each note. Both go to the beeper of the ROM.
- **Noise**: bit 4 of the first bytes of the ROM, one each 54 + 13c T-states. The throw is 512 bytes with c = 1, the brake 10 with 100, the kerb 10 with 10, a hit thing 100 with 90, the finish 100 with 10.
- **Buzz**: bit 4 of a number that counts down from n, one each 86 + 13(n >> 8) T-states. n is 1800 for the box, 1000 for the door, 100 for glass.
- **The jump**: the ROM's beeper with DE = 1 and HL = 0x200 + 2y.

| Tune | Address |
|---|---|
| start | 0x7390 |
| a new high score | 0x73DB |
| a crash | 0x7405 |
| the end | 0x742C |

## Faults that stay

- The first pass with a paper on a day shows a piece of code as the paper. The program shows a paper.
- Tiles from outside the maps, as described above.
- Kind 0 of the plan has its record in the middle of code. So from the third day on, 320 points and the noise of a hit thing come from nothing, above the window. The program does the same.
