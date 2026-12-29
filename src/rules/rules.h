#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The rules of the game: docs/map.md has them. They read the original's levels,
 * scripts and tables, and change the state here. They never draw.
 *
 * A(address) is a byte of the original at the address that it had there. On the
 * Next, the page with 0x6000 to 0x7FFF is in MMU3 while the rules run. */
#ifdef HOST
extern uint8_t memory[65536];
#define A(a) (memory[(uint16_t)(a)])
#else
#define A(a) (*(const uint8_t *)(a))
#endif
#define AW(a) ((uint16_t)(A(a) | (uint16_t)A((a) + 1) << 8))

/* Three tables of the original are above 0x8000. The program copies them to
 * where the original has nothing: [to, from, bytes]. */
#define MOVED_DOOR 0x6000       /* the pictures of a door that opens */
#define MOVED_FRAME 0x6008      /* and of a picture on the wall */
#define MOVED_WIDTHS 0x6010
#define MOVES { { MOVED_DOOR, 0x85E2, 8 }, { MOVED_FRAME, 0x8671, 8 }, { MOVED_WIDTHS, 0xB607, 292 } }

/* The controls, as bits of `keys`. */
#define KEY_RIGHT 1
#define KEY_LEFT 2
#define KEY_DOWN 4
#define KEY_UP 8
#define KEY_FIRE 16

/* The direction of the last move. */
#define GO_RIGHT 1
#define GO_LEFT 2
#define GO_UP 3
#define GO_DOWN 4

/* mode: 0 play, 1 to 0x27 the steps of losing a life, 2 also a fall through a gap. */
#define MODE_PLAY 0
#define MODE_HIT 1
#define MODE_FALL 2
#define MODE_LOST 0x28          /* the life is gone: rules_start, in the same pass */
#define MODE_SAVED 0xFE         /* the scientist is free: next level */
#define MODE_OVER 0xFF          /* no game, or the game is over */

#define PICTURE_SAVED 0x84      /* a scientist in a jar */
#define PICTURE_DOOR 0x9B
#define PICTURE_FRAME 0x9E
#define PICTURE_SNACK 0xA9
#define PICTURE_GAP 0xC1
#define PICTURE_STAIRS_UP 0x97
#define PICTURE_STAIRS_DOWN 0xC2
#define PICTURE_WALL 0xB3

#define FIGURES 9               /* what stands in the map and does something */
#define GHOSTS 7
#define NONE 255

/* A figure of the map or a ghost. x is its middle, y the height of its feet:
 * a floor has 64 pixels, and its ground is at 8. */
typedef struct {
    uint8_t next;               /* the next one in its list, or NONE */
    uint8_t kind;               /* 0: free. A figure: its picture. A ghost: how it behaves */
    uint8_t does;               /* what it does in this pass */
    int16_t y, x;
    uint8_t picture, mask;      /* a figure: the picture that shows, 0 for that of the map */
    uint8_t mirror;             /* 0x80: mirrored */
    uint8_t wait;
    uint16_t script;
    uint8_t count;              /* a figure's own counter */
    uint16_t points;            /* BCD */
    int8_t dx;                  /* pixels in a pass */
    uint8_t shown;              /* a ghost: drawn in this pass */
} thing_t;

typedef struct {
    uint8_t mode, lives, level, practice;
    uint8_t score[5];           /* BCD, the highest digits first */
    uint8_t sound;              /* a sound to start, 1 to 10. Bit 7: at once. 0: none */
    uint8_t keys;
    int16_t y, x;               /* the player, as in thing_t */
    uint8_t jump;               /* the height above the ground */
    uint8_t frame;              /* 0: not drawn */
    uint8_t facing;             /* 0x80: to the left */
    uint8_t direction, blocked;
    uint8_t spawn_wait, spawn_side;
    uint8_t taken[20];          /* the snacks that are gone: floor, character */
    uint8_t figures, ghosts;    /* the first of each list */
    thing_t figure[FIGURES], ghost[GHOSTS];
} rules_t;

extern rules_t g;

/* The level's record. */
typedef struct {
    uint16_t rows;              /* the first floor's record */
    uint16_t y, x;
    uint16_t door_list, side_list;
    uint8_t panel;
    uint8_t floors;             /* a ghost from above comes only below this floor */
    uint8_t delay;
} level_t;
extern level_t level;

/* The flags of picture n, from 0x80 up: bits 0 and 1 the width - 1, bits 2 and 3 its
 * height above the ground in characters, bits 4 to 6 its attribute, bit 7 a figure. */
extern uint8_t picture_flags[73];
#define FLAGS(n) (picture_flags[(uint8_t)((n) - 0x80)])

/* These return 0: a call into a bank gives a pointer back.
 * Once, after the original's data is in memory. */
void *rules_init(void);
/* The start of a level, a new game or a new life, by g.mode, with its first pass. */
void *rules_start(void);
/* One pass: a tenth of a second. */
void *rules_pass(void);
/* Adds points, in BCD. */
void rules_score(uint16_t points);

/* The rows of a floor's map: the address of the last entry [x][picture] at or
 * before character `column`. rules_floor sets the map that it searches. */
void rules_floor(int16_t y);
extern uint16_t floor_map;

/* From outside: a random number from 0 to `mask`, which is 7 or 15. */
uint8_t rules_random(uint8_t mask);

#endif
