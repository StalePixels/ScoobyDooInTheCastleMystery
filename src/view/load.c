/* What the game needs in RAM: the original's levels, texts and font, its pictures,
 * and our own data. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "palette/palette.h"
#include "dma/dma.h"
#include "game/shapes.h"
#include "view/inside.h"

#define TAPE_AT(a)   (7356UL + ((a) - 0x61A8))      /* the place in the file of an address */
#define SIDE         RPC_SELECT_SPRITES_PALETTE_1   /* a palette that does not show */

static const uint8_t shape_pictures[] = { SHAPES };
static const uint16_t moves[3][3] = MOVES;

static uint8_t get(uint16_t address, uint16_t n, uint8_t page, uint16_t off)
{
    request.file = 0;
    request.pos = TAPE_AT(address);
    request.len = n;
    request.page = page;
    request.off = off;
    return (uint8_t)(uint16_t)sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK);
}

/* The colours of a set, from the card to PAGE_FONT. */
static uint8_t colours_get(uint8_t set, uint8_t first, uint16_t n, uint16_t to)
{
    uint8_t bad = load_palette(set, SIDE);

    if (bad == SPO_NONE)
        return 0;
    ZXN_WRITE_MMU3(PAGE_FONT);
    sp_pal_9bit_save(SIDE, first, SP_PTR(WIN3 + to), (uint8_t)n);
    return bad;
}

void palette_put(uint8_t select, uint8_t first, uint8_t n, uint16_t from)
{
    const uint8_t *p = SP_PTR(WIN3 + from);

    ZXN_WRITE_MMU3(PAGE_FONT);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, select);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, first);
    do {
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, *p++);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, *p++);
    } while (--n);
}

/* A picture of a figure becomes patterns. Its bottom row is that of the last ones. */
static uint8_t cut_page;
static uint16_t cut_off;

static void cut(uint8_t n)
{
    const shape_t *s = shapes + n;
    cut_t *c = cuts + n;
    uint8_t x, y, k, v, top, tx, ty;
    const uint8_t *p;
    uint8_t *q;

    c->across = (s->w + 15) >> 4;
    c->down = (s->h + 15) >> 4;
    if (cut_off + ((uint16_t)(c->across * c->down) << 7) > 0x2000) {
        ++cut_page;
        cut_off = 0;
    }
    c->page = cut_page;
    c->off = cut_off;
    c->colours = 0;
    top = (c->down << 4) - s->h;
    for (ty = 0; ty != c->down; ++ty)
        for (tx = 0; tx != c->across; ++tx) {
            memset(line, 0x33, 128);
            ZXN_WRITE_MMU3(s->page);
            q = line;
            for (y = 0; y != 16; ++y) {
                k = (ty << 4) + y;
                if (k < top) {
                    q += 8;
                    continue;
                }
                p = SP_PTR(WIN3 + s->off) + (uint16_t)(uint8_t)(k - top) * s->w + (tx << 4);
                for (x = 8; x; --x) {
                    v = *p++;
                    if (v != PIC_TRANSPARENT)
                        c->colours = v & 0xF0;
                    *q = v << 4;
                    v = *p++;
                    if (v != PIC_TRANSPARENT)
                        c->colours = v & 0xF0;
                    *q++ |= v & 15;
                }
            }
            ZXN_WRITE_MMU3(cut_page);
            memcpy(SP_PTR(WIN3 + cut_off), line, 128);
            cut_off += 128;
        }
}

static void cut_all(void)
{
    static pic_t pic;
    uint8_t n;

    cut_page = PAGE_SPRITES;
    cut_off = 0;
    for (n = SHAPE_FIRST; n <= SHAPE_LAST; ++n) {
        if (shape_pictures[n - 1] == NO_SHAPE)
            continue;
        pic_get(shape_pictures[n - 1], &pic);
        shapes[n].page = pic.page;
        shapes[n].off = pic.off;
        shapes[n].w = (uint8_t)pic.w;
        shapes[n].h = (uint8_t)pic.h;
        if (n < 0x6D)
            cut(n);
    }
}

static uint8_t own_read(void)
{
    uint8_t n;

    if (sp_nex_data_seek(0UL - OWN_PAGES * 8192UL))
        return 1;
    for (n = 0; n != OWN_PAGES; ++n) {
        ZXN_WRITE_MMU3(PAGE_OWN + n);
        if (sp_nex_data_read(SP_PTR(WIN3), 0x2000) != 0x2000)
            return 1;
    }
    return 0;
}

void *view_load(void)
{
    uint8_t old3 = ZXN_READ_MMU3(), old1 = ZXN_READ_MMU1(), bad, n, k, v;

    bad = own_read() || get(0x61A8, 0x3E58, PAGE_ORIG, 0x01A8)
        || get(0xB228, 476, PAGE_FONT, 0) || get(0xB607, 292, PAGE_FONT, 0x200)
        || load_group(GROUP_PLAYER) || load_group(GROUP_GHOSTS) || load_group(GROUP_WORLD) || load_group(GROUP_TITLE);
    if (!bad) {
        colours_get(SET_GOLD, 192, 32, P_THEMES);
        colours_get(SET_GREEN, 192, 32, P_THEMES + 64);
        colours_get(SET_BLUE, 192, 32, P_THEMES + 128);
        colours_get(SET_WORLD, 0, 192, P_WORLD);
        colours_get(SET_TITLE, 0, 256, P_TITLE);
        load_palette(SET_FIGURES, RPC_SELECT_SPRITES_PALETTE_0);
        cut_all();
        /* three tables to where the rules look for them */
        for (n = 0; n != 2; ++n)
            for (k = 0; k != 8; ++k) {
                v = orig8(moves[n][1] + k);
                ZXN_WRITE_MMU3(PAGE_ORIG);
                *SP_PTR(moves[n][0] + k) = v;
            }
        ZXN_WRITE_MMU1(PAGE_FONT);
        ZXN_WRITE_MMU3(PAGE_ORIG);
        memcpy(SP_PTR(MOVED_WIDTHS), SP_PTR(WIN1 + 0x200), 292);
        ZXN_WRITE_MMU1(old1);
    }
    ZXN_WRITE_MMU3(old3);
    return (void *)(uint16_t)bad;
}
