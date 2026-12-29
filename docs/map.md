# The original's tape

What is in `SCOOBYDO.TAP`, how it is stored, and how the game behaves. `tools/map/map.json` has every item with its place in the file, and `tools/map/check.py` decodes them all to `build/map/items/`.

## From the tape to memory

| Block | Data in the file | In memory |
|---|---|---|
| BASIC loader | 24:114 | |
| `ScoobyDoo2` | 163:7168 | 0x4000: the loading screen, then 256 bytes for the printer buffer that nothing uses |
| `ScoobyDoo3` | 7356:40465 | 0x61A8 to 0xFFB8 |

Nothing is packed or scrambled. For the game, offset = 7356 + address - 0x61A8. The loader starts 0xFA00, which copies 0x5A8 bytes of system variables from 0xFA11 to 0x5C00 and jumps to the game at 0x61A8.

The start-up of the game (0x96BC) changes its own data: it adds 0xB806 to each pointer in the picture table, inverts the AND masks, and makes a byte of flags for each picture (below).

## Bytes in no item

| Range | What it is |
|---|---|
| 0xB1CC to 0xB227 | the end of a buffer |
| 0xF9D6 to 0xF9FF | the rest of the development system |
| 0xFE98 to 0xFFB8 | zeros |

The code is 0x61A8 to 0x985D. Between its routines are the tables that this page names.

## Pictures

The table at 0xB404 has 201 entries of 4 bytes: offset from 0xB806, height in characters (bit 7 is not part of it), width in characters (bit 7 says that the picture is mirrored in memory now). One bit for each pixel, rows from the top, no gaps. `tools/map/tables.py` has the name of each number.

- Figures are lines on a clear ground, with an AND mask as a picture of its own. A frame is a pair: picture, mask.
- Pictures from 0x80 up are drawn over all that is there.
- Set bits are ink. In the castle the attributes have black ink on a bright paper; outside they have bright ink on black.
- The five of the title (0x8B) are 160 x 96 pixels.

### Flags of the pictures from 0x80

| Bits | What | From |
|---|---|---|
| 0, 1 | width in characters, less 1 | the picture table |
| | the same, doubled, for the pictures in the list at 0x6280: the second half is the first one mirrored | |
| 2, 3 | height above the ground of the floor, in characters | pairs at 0x625E: up to this picture, twice the height |
| 4 to 6 | which attribute of the floor | pairs at 0x626D: up to this picture, the number |
| 7 | it does something: 0x84, 0x9B, 0x9E, 0xA9 | the second list at 0x6280 |

## Levels

Eight records of 14 bytes at 0x6290. From level 9 on, levels 5 to 8 come again.

| Offset | What |
|---|---|
| 0 | the record of the lowest floor |
| 2, 4 | the height and the place where the player starts |
| 6 | the list of ghosts that come out of doors and pictures |
| 8 | the list of ghosts that come from the sides |
| 10, 11 | attributes of the panel |
| 12 | a ghost from above comes only to floors below this one |
| 13 | the longest wait for a ghost, in passes |

A floor is 64 pixels high. Its record has 8 bytes: a pointer to its map, the picture of its wall (0xA3 or 0xA5), and 5 attributes. The wall picture is 40 pixels high, then come 16 pixels of plain floor and 8 of bricks (0xB4). The roof is the last floor and has 0 as its first attribute. Levels 4 and 8 have five floors below it, level 1 and 5 three, the others four.

A map has pairs: a character column and a picture, in the order of the columns. 0xFF ends it. A picture with bit 7 clear is negated and only stands behind: the player walks past it.

| Picture | What it does |
|---|---|
| 0x97 stairs up, 0xC2 stairs down | in the 4 characters from its column on |
| 0xC1 gap | the player falls to the floor below. That costs nothing |
| 0xAB skull | takes a life. The player leaps over it |
| 0xB3 wall | stops the player, and turns ghosts |
| 0x9B door, 0x9E picture on the wall | open, and a ghost comes out |
| 0xA9 snack | a life |
| 0x84 jar | with a friend in it in levels 1 to 4, and a scientist from 5 on. It ends the level |

## Time

A pass is 5 interrupts, 0.1 s, and the game moves in whole characters. The game waits for the fifth interrupt after the last pass. Now and then sound and drawing make a pass one interrupt longer.

## The player

Places: `x` in pixels, `y` as a height. Each floor has 64, and the player stands at 8 above its lowest line. The window is 256 x 128 pixels: `x - 128` to `x + 127`, and `y - 8` to `y + 119`. So the player is always in its middle, 120 pixels from the top.

One pass, in this order: a life is lost if something hit the player; the keys are read; a ghost comes from the side when its time is there; the player acts; the figures of the map act; the ghosts act.

What the player does at the start of a pass, on the ground:

1. Fire: a punch, frames 13, 14, 14 for as long as fire is down. Left and right turn the player. Another punch starts after that.
2. Down: to the stairs down if there are any here, else frame 19 (down on the ground).
3. Left or right: 8 pixels a pass, with frames 1 to 6. With up: up the stairs if there are any here, else a leap: the script at 0x74B6, 10 passes, 8 pixels each, to a height of 24.
4. Up: up the stairs, or a jump on the spot, the script at 0x7485.
5. Nothing: frame 11.

After stairs, the player cannot jump for 4 passes. On stairs, up and down work and nothing else, 8 pixels a pass. Going to stairs or into a gap, the player first walks to its middle, 16 pixels from its column.

- A wall 24 pixels to the left or 16 to the right stops the player: 2 passes with frame 12, and that way is closed until the other one is taken. It also ends a leap.
- A skull counts below a height of 8. At its very edge the player stops for a pass, at any other place in it a life is lost.
- A gap counts at the end of a jump, a step or a stop.

The scripts are frames. `+` and `-` change the height by 8, `s` starts and stops the way forward, `^` ends. The pairs of picture and mask are at 0x722A; a picture with bit 7 set is mirrored.

**A lost life** takes 39 passes with the script at 0x737F. The mode counts them from 1 to 0x28. After it the level goes on from the same floor, or from the place where the leap began. The figures and ghosts start anew, the snacks do not. A game has 5 lives, practice has 8, and a snack never makes more than 6.

## Figures of the map

A figure comes to be when a column or row with it comes into the window, and ends when it is 144 pixels to the side or its floor is out of view. At most 9 at a time.

- **Doors and pictures** wait for `delay` less 0 to 7 passes, and 30 passes at the start of a level. Then a ghost comes out, with the pictures at 0x85E2 or 0x8671, one for each pass. When the player is on another floor, only every fifth time.
- **The snack** gives a life when the player's `x` is that of its middle. With 6 lives it gives 1000 points. The game notes 10 snacks of a level.
- **The jar** opens when the player's `x` is that of its middle, on the same floor. It gives a life and 1000 points for each level up to 5.

## Ghosts

At most 7. One comes from the side every `delay` less 0 to 15 passes, left and right in turn, 144 pixels away. None comes into a wall, and none while a life is lost.

A list has kinds, and 0xFF at its end. The game takes the one that is 1 to 8 places from the start, round and round. A kind with bit 7 set can climb. The table at 0x6D3E has a pointer for each kind from 1:

| Offset | What |
|---|---|
| 0 | points, 2 bytes in BCD, low byte first |
| 2 | pixels in a pass |
| 3 | how it behaves. Bits 4 to 6 are the sound of its end. Bit 7: it is never mirrored |
| 4 | height above the ground |
| 5 | its script |

| Behaviour, bits 0 to 3 | |
|---|---|
| 1 | hurts. A punch ends it |
| 2 | hurts unless the player is down on the ground |
| 3 | hurts unless the player is 16 or higher |
| 4 | as 1, and it goes down through gaps and stairs to the player's floor. From the side it comes on the floor above |

A ghost of behaviour 1 turns round when one of 2 or 3 is less than 32 pixels ahead of it and goes the same way.

It hurts when it is less than 9 pixels away, at most 32 above or below. A punch counts to 24 pixels, when the player looks at it.

The script has pairs of picture and mask, one for each pass:

| Byte | |
|---|---|
| `(` `)` | the way of moving, again and again |
| `%` `&` | the way down a gap, again and again |
| `!` | the next picture is mirrored |
| `+` `-` | 8 pixels up or down |
| 0 | the end |

What comes after `)` is its end after a punch. `))` means that a punch does nothing.

## Random numbers

They come from the register R: 0 to 15 for the next ghost from the side, 0 to 7 for a door and for the place in a list.

## Controls

| | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| Keys | Z | X | O | K | P |

The menu lets the player choose others, or a Kempston, Interface 2 or cursor joystick. Y ends a game, U stops it and goes on. The game reads the keys once in a pass.

## The menu

The texts are at 0x7B92 to 0x8283. 0x16 has a row and a column behind it. `^`, `+` or a set bit 7 ends a text. The line at the bottom of the picture goes by 1 pixel in each interrupt; `(` starts a text and `)` goes back to it.

The table of high scores at 0x7BB2 has 10 names of 4 letters, each with a score of 10 BCD digits. A practice game does not count.

## Sound

A request with bit 7 set starts at once. Any other one waits until the sound that plays is over, and the last request counts. Each interrupt plays one note with the beeper routine of the ROM: a period of 8 x (n + 30.125) T-states, 2 to 5 times. The table at 0x9496 has 4 bytes for each sound: a pointer to its periods, the cycles less 1, the notes.

| Sound | When |
|---|---|
| 1, 7 | the end of a ghost |
| 2 | a door or a picture opens |
| 5 | a punch |
| 6 | a lost life |
| 8 | a snack |
| 9 | the jump of a spring, the picture 0x56 |
| 3, 4, 10 | never |

## Faults of the original

Our game does not have these.

- The game clears 5 of its 10 places for the snacks that are gone at the start of a level, and looks for a free one in 9 bytes only. So a snack can come back, and one that is new can be missing.
- A ghost of behaviour 1 turns round for one that is on another floor.
- At the end of stairs, the game looks for a gap on the wrong floor. The player can walk away and fall where there is no gap.
