# Paperboy

Paperboy, Elite, 1986, on the ZX Spectrum Next. This is an enhancer: an engine that plays your own copy of the game, with 256-colour pictures, smooth scrolling, hardware sprites and a new picture in each video frame. The rules, the speed, the texts and the tunes are those of the original.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

You need the original game as `PAPERBOY.TAP`. The program reads its map, pictures, texts and tunes from that file, and has none of them itself.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title: the front page of The Daily Sun, with the paperboy"> <img src="docs/screenshots/street.png" width="256" height="192" alt="The paperboy throws at a house, and a cat runs over the lawn"> <img src="docs/screenshots/course.png" width="256" height="192" alt="The training course, with targets, ramps and the water">

## Get the game

The game is on SPUN, the Next's package manager: [Paperboy Enhancer](https://spun.nextbestnetwork.com/catalogue/80jv9g). On a Next with SPUN:

```
.spun get 80jv9g
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/80jv9g/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/paperboy](https://www.stalepixels.com/dev/spooge/paperboy/).

## Play

Put `Paperboy.nex` in a folder on the SD card and start it from the NextZXOS Browser. If `PAPERBOY.TAP` is not in the same folder, the program downloads it once, over WiFi.

Deliver The Daily Sun for a week, from Monday to Sunday.

- The bright houses have a subscription. Throw a paper at the door, or in the box for more points.
- A subscriber with no paper, or with a broken window, is lost. When all of them have their paper, one more house comes back.
- What you break at the dark houses is for the bonus.
- You carry 10 papers. A parcel in the street has 10 more.
- At the end of the street is the training course: hit the targets and use the ramps to jump over the water.

On the title, 1 changes the controls and 0 starts the game. SPACE shows the high scores.

| Controls | Left | Right | Faster | Slower | Throw |
|---|---|---|---|---|---|
| Keyboard | O | P | Q | A | N |
| Sinclair | 6 | 7 | 9 | 8 | 0 |
| Cursor | 5 | 8 | 7 | 6 | 0 |
| Kempston | joystick | | | | button |

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Paperboy.nex
make release    build/release/Paperboy.nex
```

The build does not need the original. The tools for the pictures and the tests do: put `PAPERBOY.TAP` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
