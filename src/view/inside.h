/* What the files of bank view share. */
#ifndef INSIDE_VIEW_H
#define INSIDE_VIEW_H

#include <stdint.h>
#include "game/game.h"

/* --- the level in columns ---------------------------------------------------
 *
 * The level is 240 characters wide and 384 pixels high, a floor for each 64: at most
 * five and the roof. A column of pixels has its 384 bytes from the top down, so
 * row = 383 - height. A page has 2 characters. */
#define WORLD_COLUMNS 240
#define WORLD_ROWS    384
#define COLUMN_PAGE(c) (PAGE_WORLD + ((uint8_t)(c) >> 1))
#define COLUMN_AT(c)   ((c) & 1 ? 3072 : 0)

/* A finished picture: 8 bits for a pixel, inside one page. */
typedef struct {
    uint8_t page, w, h;
    uint16_t off;
} shape_t;

/* A figure for the sprites: `across` x `down` patterns of 16 x 16 with 4 bits for a
 * pixel, row by row. */
typedef struct {
    uint8_t page, colours, across, down;
    uint16_t off;
} cut_t;

/* By the original's number of the picture. Both are in main memory. */
extern shape_t shapes[0xC3];
extern cut_t cuts[0x6D];

/* PAGE_FONT has the palettes too, each 2 bytes for a colour. */
#define P_THEMES  0x0800        /* 3 x 32 colours: gold, green, blue */
#define P_WORLD   0x0900        /* 192 colours */
#define P_TITLE   0x0B00        /* 256 colours */

/* The first page of data/own.bin: tools/art/own.py writes it. */
#define OWN_MAP   0x0000        /* the tilemap of the panel: 40 x 32 x 2 bytes */
#define OWN_TILES 0x0A00        /* 32 tiles of 32 bytes: the frame */
#define OWN_CARPET 0x0E00       /* 32 x 16 pixels: the floor in front of a wall */
#define OWN_SKY   0x1000        /* 384 rows: the night */
#define OWN_STARS 0x1200        /* columns of 16-bit row and colour, for each character: see world.c */
#define OWN_PAGES 11            /* this page, then the picture of the menu in columns */

/* scene.c's tables. An index into an array of a 16K bank makes z80asm warn, so all
 * tables of this bank are in main memory (data.c). */
typedef struct {
    uint8_t kind, picture, mirror;
    int16_t x, y;
} drawn_t;
#define SEEN     (GHOSTS + 1)
#define EACH     6

typedef struct {
    uint8_t on, picture, set, mirror, new_set;
    int16_t x, y, was_x, was_y;
} seen_t;
extern drawn_t drawn[FIGURES];
extern seen_t seen[SEEN];
extern uint8_t order[SEEN];             /* the numbers of `seen`, the nearest first */
extern uint8_t sprites[SEEN * EACH * 5];
extern uint8_t line[128];
extern uint8_t score_shown[5];
extern char text[11];

/* menu.c's tables, for the same reason. */
extern uint8_t glyph[8];
extern char digits[11];
extern uint8_t bits[160];               /* the line that goes by: a byte for each column, the top row in bit 7 */
extern uint8_t letter_bits[8];
extern uint8_t new_rows[5], new_keys[5];

/* columns.asm: n bytes of a column of pixels from `from`, with `step` bytes from one
 * to the next, to `to`. Index 227 leaves what is there. */
extern const uint8_t *put_from;
extern uint8_t *put_to;
extern uint8_t put_step, put_rows;
void column_put(void);

/* world.c */
void world_make(void);                  /* the level of the rules */
void world_piece(uint8_t n, int16_t left, int16_t height, uint8_t mirror);
void world_bare(uint8_t column, uint8_t floor);     /* 16 x 16 pixels of plain wall */

/* load.c */
void palette_put(uint8_t select, uint8_t first, uint8_t n, uint16_t from);

#endif
