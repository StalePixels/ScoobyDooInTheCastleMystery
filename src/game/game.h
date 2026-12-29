/* What the parts of the program share: the pages, main memory, and the calls
 * into the banks. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- pages ------------------------------------------------------------------
 *
 * 10          the tilemap at 0x4000, and the system variables of NextZXOS
 * 11          the tiles
 * 18 to 27    Layer 2, 320 x 256 (bank 9)
 * 28, 29      SPO/OGE: where the files are on the card
 * 32 to 37    banks rules (16), view (17) and menu (18)
 * 40 to 42    SPO/OGE: pages boot and disk, and the index of the pictures
 * 44, 45      the original from 0x6000 to 0x9FFF
 * 46          the original's font
 * 48 to 64    gfx/pictures.json: the original's pictures, and the finished ones
 * 66 to 76    data/own.bin
 * 78 to 80    the picture in the frame of the menu
 * 96 to 215   the level, as the window shows it, in columns
 * 216 to 223  the figures, cut into sprites
 *
 * Pages above 95 need a Next with 2 MB. */
#define BANK_RULES    16
#define BANK_VIEW     17
#define BANK_MENU     18
#define PAGE_TILES    11
#define PAGE_LAYER2   18
#define PAGE_ORIG     44
#define PAGE_FONT     46
#define PAGE_OWN      66
#define PAGE_FRAMED   78
#define PAGE_WORLD    96
#define PAGE_SPRITES  216

/* MMU0, MMU1 and MMU3 are windows of 8K after the load. A function that uses one
 * maps it first, and nothing expects to find it as it was. So there is no ROM, and
 * no file call is possible after view_load. MMU2 stays page 10. */
#define WIN0          0x0000
#define WIN1          0x2000
#define WIN3          0x6000

/* The panel and the frame of the screen: tools/art/panel.py makes the map. */
#define TMAP          SP_PTR(0x4000)
#define TILE_AT(row, col) (TMAP + ((uint16_t)(row) * 40 + (col)) * 2)

/* NextRegs with no name in z88dk's zxn.h. */
#define NR_ULA          0x68
#define NR_DISPLAY      0x69            /* bit 7: Layer 2 shows */
#define NR_TILEMAP      0x6B
#define NR_TILE_MAP     0x6E
#define NR_TILE_SHAPES  0x6F
#define NR_LAYER2       0x70
#define NR_LAYER2_X8    0x71            /* bit 8 of the scroll to the left */
#define NR_TILE_CLEAR   0x4C

/* --- main memory: sys.c ----------------------------------------------------- */

void sys_start(void);
extern volatile uint8_t ticks;          /* frame interrupts */
extern uint8_t steps;                   /* frames in a pass: 5 at 50 Hz, 6 at 60 Hz */
void tick_wait(void);                   /* for the next frame interrupt */
uint8_t orig8(uint16_t address);        /* a byte of the original, 0x6000 to 0x9FFF. It maps MMU3 */
extern orig_read_t request;             /* a request for orig_read must be here */

/* The controls: each a row of port 0xFE and a key in it, left right up down fire. */
extern uint8_t control;                 /* 0 keyboard, 1 Kempston, 2 Interface 2, 3 cursor keys */
extern uint8_t key_rows[5], key_bits[5];
uint8_t row_read(uint8_t high);         /* the keys that are down in rows of port 0xFE */
uint8_t controls_read(void);            /* KEY_* */
void keys_up(void);                     /* waits until no key is down */
uint8_t letter_read(void);              /* the letter or digit of a key that goes down, 13 or ' ', or 0 */

/* Sound. Call sound_frame in every frame. */
void sound_ask(uint8_t n);              /* a sound of the original, 1 to 10, bit 7: at once */
void sound_frame(void);
void sound_stop(void);

void text_tiles(uint8_t row, uint8_t col, const char *s, uint8_t attr);

/* --- bank view ---------------------------------------------------------------- */

void *view_load(void);                  /* the original and our data to RAM. Not 0: the card failed */
void *view_start(void);                 /* the panel, palettes, sprites */
void *view_level(void);                 /* draws the level that starts, and shows it */
void *view_again(void);                 /* the same level after a lost life */
void *view_pass(void);                  /* after a pass of the rules */
void *view_step(uint8_t n);             /* the picture n steps after the last pass: 1 to `steps` */
void *view_show(void);                  /* right after the interrupt: that picture goes on the screen */
void *view_hide(void);                  /* no window and no figures */
void *view_panel(void);                 /* level, lives and score */
extern uint8_t view_ready;

/* --- bank menu ---------------------------------------------------------------- */

void *menu_run(void);                   /* until a game starts. g.mode says from where it comes */

#endif
