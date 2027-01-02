# Paperboy

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Paperboy.nex`. `make release` builds `build/release/Paperboy.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use; `src/spooge.h` and `src/game/pages.h` have
the others.

## How this game works

It is an engine for the player's file, and not the original's code in C. Read `docs/map.md` first: it has the rules of the original.

| Path | What it is |
|---|---|
| `src/game/start.c` | what is needed once: the group of pictures, the title and the panel, the palettes, the noise from the ROM |
| `src/game/machine.c`, `sound.asm` | main memory: the time, the interrupts, the sounds, the keys, the bytes of the original, and the way into the bank of the drawing |
| `src/game/pages.h` | the pages of the game. All are below 96, so it runs on a Next with 1 MB |
| `src/rules/` | bank `rules` (16). `rules.c` is a pass of the game, `houses.c` the houses and the report of a day, `flow.c` the order from the title to the high scores. `state.c` has the state, in main memory |
| `src/rules/cost.h` | the original's time for each part of its work. `test/rules/rules.py --fit` writes it |
| `src/view/` | bank `view` (17): `view.c` the buffers, `street.c` the street, `panel.c` the panel, the ticker and the letters, `screens.c` the title, the report and the high scores, `sprites.c` all that moves, `window.asm` the DMA |
| `src/view/ramps.h`, `colours.c` | palette indexes that the program uses. `tools/art/sprites.py` writes them |
| `data/screens.bin` | the masks of the title and the panel. `tools/art/screens.py` writes it |
| `tools/map/` | `items.py` writes `map.json` and `gfx/pictures.json`: change the program, not the files. `check.py` decodes the map |
| `tools/art/` | the programs that paint. `all.sh` runs them all and makes the masks |

### The rules

`src/rules/` is portable C. It changes the state, never draws, and calls only what `rules.h` lists. With `HOST` it compiles on a PC, where `test/rules/` compares its state, the map and the street's pixels with the original's in each pass. A change of the rules must keep that equal.

### Time

The original has no clock: each part of its work takes its time. The rules count that work with `COST`, and `spend()` lets the time go by with a picture for each frame. A pass lasts about four frames, and the street, the rider and all things go to their new places evenly in that time (`slide_t`). When the program is late it leaves out a picture and not time. After a wait that does not use `spend()`, set `seen` to `frames`.

### The picture

- The street is drawn in a ring of 256 x 256 pixels, pages 80 to 87. `moved` in `street.c` is how far the world has gone. Only the 29 cells of a new strip are drawn, outside the window, and marks that stay in the street.
- For each frame the window of 176 x 120 pixels is copied by DMA from the ring to the buffer of Layer 2 that is not shown. Then the parts of the panel that this buffer has old are drawn.
- Palette indexes 0 to 11 are the roof, the front and the side of a house. The tiles are there in four sets of colours, pages 54, 55 and 88 to 93, and each house takes the next set.
- Everything that moves is a 4-bit sprite. A picture of 24 x 24 is up to four patterns, and an empty one has none. All are in pattern memory from the start, except those of a crash. The groups 12, 13 and 15 of the sprite palette are the same indexes as in the Layer 2 palette, because marks of these pictures also stay in the street.
- Places of sprites are rounded up, so that a thing that lies in the street keeps its pixel on it.
- The title and the panel are packed in the original, so `gfx/pictures.json` cannot have them. `screen_load` unpacks them and puts them over their masks.
- The title has the second palette of Layer 2.

### The sound

CTC channel 0 times each change of the speaker. The rules put sounds in a ring and go on, and the time of the original's sound goes to `cost`. A wait shorter than the interrupt itself takes time from the next ones (`level_set`). `noise_runs` has the original's noise, from the ROM of a 48K Spectrum, prepared at the start.

### Memory windows

During the game MMU0 and MMU1 are windows for pages. So there is no ROM, and no file call is possible after `game_load`. A function maps the window that it uses and does not put it back. The interrupts use neither.

### Where it is not the original

- The street and everything on it move on each frame, and not once in a pass.
- During a crash the things in the street stay in the picture.
- The report of a day has houses and a street of its own.
- The ticker moves its letters in, and they do not appear whole.
- The noise of a throw is about a tenth longer: the original changes the speaker faster than the interrupt can.
- A lost house in the report gets dark at once, and does not flash.
