# Scooby Doo in the Castle Mystery: the enhancer

A mod for the ZX Spectrum Next of a Spectrum game. The NEX reads the levels, scripts, texts, sounds and pictures from the player's own tape image. The rules are our own C and behave as the original does. Our own masks make its pictures 256-colour ones. It is in C for z88dk with zsdcc, on the framework at `lib/gitinit2gameshit` (the `sp_` functions) and on SPO/OGE, the start-up and the loads that `spooge.py` made.

## Where to read

- `docs/map.md`: what is on the tape, and how the original behaves.
- `src/rules/rules.h`: the state of the game, and how the rules reach the tape's bytes.
- `src/game/game.h`: the memory plan, and the calls between the banks.
- `src/view/inside.h`: the level in columns, the figures, our own data.
- `src/spooge.h`, `src/disk/disk.h`: the memory plan, the results and the interface of SPO/OGE.
- `gfx/README.md`: the tables, the masks and `tools/masks.py`.
- `test/README.md`: the tests.
- The framework's `README.md`, `docs/tools.md`, `docs/getting-started.md`, and the doc of each library folder. Read a folder's doc before you call its functions: it gives each function's arguments, the MMU slots and registers it changes, the library functions it calls, and where it may be linked.

## The program

| Where | Files | What they do |
|---|---|---|
| main memory | `main.c` | the start, the passes and the time |
| main memory | `game/sys.c` | the interrupt, the sound, the keys |
| main memory | `rules/state.c`, `view/data.c` | the state, the tables of the view |
| main memory | `view/columns.asm` | a column of pixels |
| bank `rules` (16) | `rules/rules.c` | everything that happens in the game |
| bank `view` (17) | `view/load.c` | the loads, the figures cut into sprites |
| | `view/world.c` | the level as one picture |
| | `view/scene.c` | the window, the sprites, the panel |
| bank `menu` (18) | `menu/menu.c` | the menu, the high scores, the pages between levels |

`src/boot/`, `src/disk/`, `src/spooge.h`, `spooge.mk` and `tools/config.py`, `originals.py`, `pack.py`, `pictures.py`, `masks.py` are SPO/OGE's. Do not edit them.

### The tape is memory

The page with the original's 0x6000 to 0x7FFF is in MMU3 while the rules run. `A(address)` is the byte at an address of the original. Three tables from above 0x8000 are copied to 0x6000, where the original has nothing (`MOVES` in `rules.h`). `orig8` reads up to 0x9FFF for the menu and the sound.

After `view_load`, MMU0, MMU1 and MMU3 are windows that any function can use, so there is no ROM and no file call. MMU2 stays page 10, with the tilemap.

### Time

A pass of the rules is a tenth of a second: 5 frames at 50 Hz, 6 at 60 Hz. The rules move everything in the original's steps. `view_step` makes the pictures between two passes, with everything on its way. When a picture takes longer than a frame, the next one is further on, and the game stays on time.

### The picture

- `world_make` draws the whole level once, into 120 pages. Layer 2 has a part of it around the window and scrolls. Each pass brings one more column or row of characters.
- Doors, pictures on the wall, snacks and scientists change in the level and in Layer 2 (`figures_draw`).
- The player and the ghosts are 4-bit sprites, 6 patterns each, with 6 more for their next picture.
- The panel and the frame are the tilemap. Its tiles are the logo, the face, the lives, the original's font, and our own frame.
- Colour 227 is transparent. In 4-bit pictures that is colour 3, so no palette of 16 uses its colour 3.

### Sound

`sound_frame` plays a note of the original for each fiftieth of a second: the times of its speaker, added up to a level for each video line. The interrupt puts them into the copper's list, and the copper writes one to the DAC in each line.

### Generated files

| Program | Writes |
|---|---|
| `tools/map/items.py` | `tools/map/map.json` |
| `tools/map/tables.py` | `gfx/pictures.json`, `src/game/shapes.h` |
| `tools/art/figures.py`, `world.py`, `title.py`, `loading.py` | the PNGs in `art/`, from the original's pixels. `tools/masks.py` makes the masks and palettes of them |
| `tools/art/menu.py`, `panel.py`, `own.py` | `data/own.bin`: the panel, the floor, the night, the picture behind the menu. Nothing in it is from the original |

To change a colour: edit the program, run it, then `tools/masks.py palette SET PNG` and `tools/masks.py make`. The PNGs of the three wall colours are in `build/art/`.

## Rules for a change

- The rules never draw, and the view never changes the state of the game.
- A change to `rules.c` keeps `test/rules/run.py` equal to the original, pass by pass.
- The game does not have the faults of the original. `docs/map.md` lists them, and `WITH_FAULTS` in `rules.c` puts them back for the comparison only.
- An array of a 16K bank makes z80asm warn when code takes an index into it, so the view's tables are in `view/data.c`.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/ScoobyDooInTheCastleMystery.nex`. `make release` builds `build/release/ScoobyDooInTheCastleMystery.nex`,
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
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

`src/game/game.h` has the pages of the game, and `src/spooge.h` those of SPO/OGE.
The program needs a Next with 2 MB (`--nex-2mb` in the `Makefile`).
