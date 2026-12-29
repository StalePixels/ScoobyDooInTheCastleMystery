# Tests

Each needs the original in `original/`. The variables of the shell name what is outside the project, and a test says which one is missing.

| Test | What it checks | Needs |
|---|---|---|
| `tools/map/check.py` | every item of the tape is where the map says | |
| `tools/masks.py check` | each mask is that of its PNG | the PNGs in `art/` |
| `test/nothing_of_the_original.py` | nothing of the original is in the NEX or in a file for git | |
| `test/rules/run.py` | our rules are equal to the original, pass by pass, on all levels | a C compiler, `PINESY`, `SCOOBY_ROMS` |
| `test/next/lockstep.py` | the rules on the Next are equal to the original, the sprites and Layer 2 are those of the state, and no frame is late | `PINESY_HARNESS`, `PINESY_HARNESS_IMAGES` |
| `test/next/sound.py` | each sound has the original's notes, and the speaker is on for the right time | the same |
| `test/next/pages.py` | a high score with a typed name, and new keys | the same |
| `next.py sixty 33 test/next/sixty.lua` | 6 frames in a pass at 60 Hz, and none late | the same |
| `SD_LEVEL=0 SD_AT=224,136 SD_KEYS="enter:18:18.3 z:21:22.4 enter:26:26.4" next.py rescue 34 test/next/rescue.lua` | a rescue, its page, and the start of level 2 | the same |
| `next.py worst 36 test/next/worst.lua` | the most ghosts at once: how many frames are late | the same |
| `SD_NO_TAPE=1 next.py missing 26 test/next/missing.lua 'mame -rs232_esp ""'` | without the original and without WiFi, the start-up stops and says so | the same |
| `next.py NAME 30 test/next/tour.lua "snap 26"` | nothing by itself: it goes to a place in a level, for a look | the same |
| `next.py NAME 45 test/next/shots.lua` | nothing by itself: it takes pictures of a scene | the same |
| `test/next/next.py` | nothing by itself: it runs the program with a Lua script of yours | the same |

- `PINESY`: the emulator, MAME or Pinesy. `SCOOBY_ROMS`: the folder with MAME's ROM set `spectrum`.
- `PINESY_HARNESS`: the folder of pinesy-harness. `PINESY_HARNESS_IMAGES`: a folder for its clone of the SD card.

`BUILD_TYPE` chooses the build for the tests on the Next, `release` when it is not set. All runs are without a window and without sound.
