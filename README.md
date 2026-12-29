# Scooby Doo in the Castle Mystery

An enhancer for the ZX Spectrum Next: your own tape of the Spectrum game from 1986, with 256 colours, hardware sprites and smooth movement.

Velma, Fred, Daphne and Shaggy are in jars, each somewhere up in a castle. Climb the stairs, leap over the skulls, punch the ghosts out of the way, and free them. After the four of them come the mad scientists, for as long as you last.

The levels, ghosts, texts and sounds come from the original while the game runs. The program has none of it. It is a new engine with our own colours on the original's pictures, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/velma.png" width="320" height="256" alt="Scooby punches a ghoul beside Velma's jar"> <img src="docs/screenshots/title.png" width="320" height="256" alt="The title: Velma, Scooby, Shaggy, Daphne and Fred"> <img src="docs/screenshots/springs.png" width="320" height="256" alt="Springs in the green halls of level 2">

## Get the game

The game is on SPUN, the Next's package manager: [Scooby Doo in the Castle Mystery Enhancer](https://spun.nextbestnetwork.com/catalogue/c9bury). On a Next with SPUN:

```
.spun get c9bury
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/c9bury/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/scooby_doo_in_the_castle_mystery](https://www.stalepixels.com/dev/spooge/scooby_doo_in_the_castle_mystery/).

## What you need

- A ZX Spectrum Next with 2 MB, and NextZXOS.
- The original game, `SCOOBYDO.TAP`, 47822 bytes. When it is not on the card, the program gets it over WiFi.

Put `ScoobyDooInTheCastleMystery.nex` in a folder on the SD card, with `SCOOBYDO.TAP` beside it if you have it, and start the NEX from the Browser.

## Play

| | Keys |
|---|---|
| Left, right | Z, X |
| Up: jump, stairs up | O |
| Down: get down, stairs down | K |
| Fire: punch | P |
| Stop, and go on | U |
| End the game | Y |

- Left or right with up is a leap. It takes you over skulls and gaps.
- Hold fire to go on punching. Left and right turn you while you do.
- A box of Scooby Snacks is a life. So is everyone you free.
- A gap in the floor takes you down a floor and does you no harm.
- Some ghosts cannot be punched. Get down, or leap.

In the menu, ENTER starts a game. J chooses a joystick: Kempston, Interface 2 or cursor keys. K lets you choose the keys. P is practice: any of the first four levels, with 8 lives and no high score.

## Build

You need git, GNU make, Python 3.9 or later and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

This makes `build/release/ScoobyDooInTheCastleMystery.nex`. The build does not need the original. [AGENTS.md](AGENTS.md) explains the program, and [docs/map.md](docs/map.md) the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
