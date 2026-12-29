/* The window on the level, the figures, and the panel.
 *
 * Layer 2 has the level around the window, and scrolls. A character of new columns or
 * rows goes to it before the window gets there. The rules move everything ten times
 * in a second; the pictures between two passes have it on the way. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "dma/dma.h"
#include "view/inside.h"

#define LEFT     32                     /* the window on the screen: 256 x 128 */
#define TOP      32
#define CLIP_RIGHT 143                  /* its last column, halved */
#define CLIP_LOW 159                    /* and its last row */
#define KEPT_W   36                     /* what Layer 2 has of the level, in characters */
#define KEPT_H   144                    /* and in rows */
#define SHOWN_AS 0x722A                 /* the original's table: picture and mask of each frame */

uint8_t view_ready;

/* ---- the window ---- */

static int16_t kept_c, kept_r;          /* the first character and row that Layer 2 has */
static int16_t cam_x, cam_r;            /* the window's first column and row in the level */
static int16_t was_x, was_r;            /* the same, before the last pass */

/* Rows r to r + n - 1 of a character of the level, to Layer 2. */
static void strip(int16_t c, int16_t r, int16_t n)
{
    uint8_t x, m, part;
    uint8_t *q;
    const uint8_t *p;

    if (r < 0) {
        n += r;
        r = 0;
    }
    if (r + n > WORLD_ROWS)
        n = WORLD_ROWS - r;
    if (n <= 0 || c < 0 || c >= WORLD_COLUMNS)
        return;
    ZXN_WRITE_MMU1(COLUMN_PAGE((uint8_t)c));
    p = SP_PTR(WIN1) + COLUMN_AT((uint8_t)c) + r;
    m = (uint8_t)c;
    while (m >= 40)
        m -= 40;
    ZXN_WRITE_MMU0(PAGE_LAYER2 + (m >> 2));
    q = SP_PTR((uint16_t)(m & 3) << 11 | (uint8_t)r);
    part = 0;
    if ((uint16_t)(uint8_t)r + n > 256)
        part = (uint8_t)(0 - (uint8_t)r);       /* the rows to the end of the column */
    for (x = 8; x; --x) {
        if (part) {
            sp_dma_copy(p, q, part);
            sp_dma_copy(p + part, SP_PTR((uint16_t)q & 0xFF00), n - part);
        } else
            sp_dma_copy(p, q, n);
        p += WORLD_ROWS;
        q += 256;
    }
}

static void strips(int16_t c, uint8_t across, int16_t r, uint8_t n)
{
    for (; across; --across, ++c)
        strip(c, r, n);
}

static void camera_get(void)
{
    cam_x = g.x - 128;
    cam_r = 264 - g.y;
}

static void window_fill(void)
{
    camera_get();
    was_x = cam_x;
    was_r = cam_r;
    kept_c = (cam_x >> 3) - 2;
    kept_r = cam_r - 8;
    strips(kept_c, KEPT_W, kept_r, KEPT_H);
}

/* The camera went on by at most a character each way. */
static void window_move(void)
{
    int16_t c, r;

    was_x = cam_x;
    was_r = cam_r;
    camera_get();
    c = (cam_x >> 3) - 2;
    r = cam_r - 8;
    if (c != kept_c) {
        strip(c > kept_c ? c + KEPT_W - 1 : c, r, KEPT_H);
        kept_c = c;
    }
    if (r != kept_r) {
        strips(c, KEPT_W, r > kept_r ? r + KEPT_H - 8 : r, 8);
        kept_r = r;
    }
}

/* What changed in the level goes to Layer 2, where it has that. */
static void window_patch(int16_t c, uint8_t across, int16_t r, uint8_t n)
{
    for (; across; --across, ++c)
        if (c >= kept_c && c < kept_c + KEPT_W && r + n > kept_r && r < kept_r + KEPT_H)
            strip(c, r < kept_r ? kept_r : r, r < kept_r ? n - (kept_r - r) : r + n > kept_r + KEPT_H ? kept_r + KEPT_H - r : n);
}

/* ---- the figures of the map ---- */


static void piece_draw(uint8_t n, int16_t x, int16_t y, uint8_t mirror)
{
    uint8_t w = shapes[n].w, h = shapes[n].h;

    x -= w >> 1;
    world_piece(n, x, y, mirror);
    window_patch(x >> 3, w >> 3, WORLD_ROWS - y - h, h);
}

/* A figure is not there any more: its place looks as the map has it. */
static void figure_leave(drawn_t *d)
{
    uint8_t n;

    switch (d->kind) {
    case PICTURE_DOOR:
        if (d->picture && d->picture != PICTURE_DOOR)
            piece_draw(PICTURE_DOOR, d->x, d->y, 0);
        break;
    case PICTURE_FRAME:
        if (d->picture && d->picture != 0xA1)
            piece_draw(0xA1, d->x, d->y, 0);
        break;
    case PICTURE_SNACK:
        for (n = 0; n != sizeof g.taken; n += 2)
            if (g.taken[n] == (uint8_t)((uint16_t)d->y >> 6) && g.taken[n + 1] == (uint8_t)((uint16_t)d->x >> 3)) {
                n = (uint8_t)((uint16_t)d->x >> 3) - 1;
                world_bare(n, (uint8_t)((uint16_t)d->y >> 6));
                window_patch(n, 2, WORLD_ROWS - d->y - 16, 16);
                break;
            }
    }
    d->kind = 0;
}

static void figures_draw(void)
{
    uint8_t n;
    drawn_t *d = drawn;
    const thing_t *t = g.figure;

    for (n = FIGURES; n; --n, ++d, ++t) {
        if (d->kind && (d->kind != t->kind || d->x != t->x || (d->y ^ t->y) & ~63))
            figure_leave(d);
        if (!t->kind)
            continue;
        if (!d->kind) {
            d->kind = t->kind;
            d->x = t->x;
            d->picture = 0;
        }
        d->y = t->y;
        if (t->picture && (t->picture != d->picture || t->mirror != d->mirror)) {
            d->picture = t->picture;
            d->mirror = t->mirror;
            piece_draw(t->picture, t->x, t->y, t->mirror);
        }
    }
}

/* ---- the sprites ----
 *
 * The player is 0, the ghosts are 1 to 7. Each has 12 patterns: the 6 that show, and 6
 * for the next picture. */

static uint8_t scroll_x, scroll_x_high, scroll_y;

static void picture_set(uint8_t n, uint8_t picture)
{
    seen_t *s = seen + n;
    const cut_t *c;

    if (s->picture == picture)
        return;
    s->picture = picture;
    s->set ^= 1;
    c = cuts + picture;
    ZXN_WRITE_MMU3(c->page);
    sp_spr_4bpp_pattern_upload(n * 12 + (s->set ? EACH : 0), c->across * c->down, SP_PTR(WIN3 + c->off));
}

static void place_set(seen_t *s, int16_t x, int16_t y)
{
    if (s->on) {
        s->was_x = s->x;
        s->was_y = s->y;
    } else {
        s->was_x = x;
        s->was_y = y;
    }
    s->x = x;
    s->y = y;
    s->on = 1;
}

static void figures_get(void)
{
    uint8_t n, k, at = SEEN;
    seen_t *s = seen;
    const thing_t *t;

    if (g.frame) {
        ZXN_WRITE_MMU3(PAGE_ORIG);
        k = *SP_PTR(SHOWN_AS + ((uint16_t)g.frame << 1));
        s->mirror = (k ^ g.facing) & 0x80;
        place_set(s, g.x, g.y + g.jump);
        picture_set(0, k & 0x7F);
    } else
        s->on = 0;
    for (n = 0; n != GHOSTS; ++n)
        if (!g.ghost[n].kind || !g.ghost[n].shown)
            seen[n + 1].on = 0;
    order[0] = 0;
    for (n = 1; n != SEEN; ++n)
        order[n] = 0xFF;
    /* the last of the list is the nearest */
    for (n = g.ghosts, k = 0; n != NONE; n = g.ghost[n].next)
        ++k;
    at = k;
    for (n = g.ghosts; n != NONE; n = t->next, --at) {
        t = g.ghost + n;
        if (!t->kind || !t->shown)
            continue;
        order[at] = n + 1;
        s = seen + n + 1;
        s->mirror = t->mirror;
        place_set(s, t->x, t->y);
        picture_set(n + 1, t->picture);
    }
}

static uint8_t now;                     /* the step of the picture */

static int16_t between(int16_t a, int16_t b)
{
    int16_t d = b - a;

    if (!d || now == steps)
        return b;
    if (d < 0)
        return a - (int16_t)((uint16_t)(-d) * now / steps);
    return a + (int16_t)((uint16_t)d * now / steps);
}

void *view_step(uint8_t step)
{
    int16_t x, r, left, top, sx, sy;
    uint8_t n, k, tx, ty, pattern, at;
    uint8_t *b = sprites;
    const seen_t *s;
    const cut_t *c;

    now = step;
    x = between(was_x, cam_x);
    r = between(was_r, cam_r);
    scroll_y = (uint8_t)(r - TOP);
    left = x - LEFT;
    while (left < 0)
        left += 320;
    while (left >= 320)
        left -= 320;
    scroll_x = (uint8_t)left;
    scroll_x_high = (uint8_t)((uint16_t)left >> 8);
    for (n = 0; n != SEEN; ++n) {
        k = order[n];
        s = seen + (k & 7);
        if (k == 0xFF || !s->on) {
            for (k = EACH; k; --k, b += 5)
                b[3] = 0x40;
            continue;
        }
        at = k * 12 + (s->set ? EACH : 0);
        c = cuts + s->picture;
        left = between(s->was_x, s->x) - x + LEFT - (c->across << 3);
        top = WORLD_ROWS + TOP - between(s->was_y, s->y) - r - (c->down << 4);
        k = EACH;
        sy = top;
        for (ty = 0; ty != c->down; ++ty, sy += 16) {
            sx = left;
            for (tx = 0; tx != c->across; ++tx, sx += 16, b += 5, --k) {
                if (sx <= LEFT - 16 || sx >= LEFT + 256 || sy <= TOP - 16 || sy >= TOP + 128) {
                    b[3] = 0x40;
                    continue;
                }
                pattern = at + ty * c->across + (s->mirror ? c->across - 1 - tx : tx);
                b[0] = (uint8_t)sx;
                b[1] = (uint8_t)sy;
                b[2] = c->colours | (s->mirror ? 8 : 0) | ((uint8_t)((uint16_t)sx >> 8) & 1);
                b[3] = 0xC0 | pattern >> 1;
                b[4] = 0x80 | (pattern & 1) << 6;
            }
        }
        for (; k; --k, b += 5)
            b[3] = 0x40;
    }
    return 0;
}

static void sprites_send(void)
{
    const uint8_t *p = sprites;
    uint8_t n;

    IO_SPRITE_SLOT = 0;
    for (n = (uint8_t)(SEEN * EACH * 5); n; --n)
        IO_SPRITE_ATTRIBUTE = *p++;
}

void *view_show(void)
{
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_X, scroll_x);
    ZXN_WRITE_REG(NR_LAYER2_X8, scroll_x_high);
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, scroll_y);
    sprites_send();
    if (!view_ready) {
        view_ready = 1;
        ZXN_WRITE_REG(NR_DISPLAY, 0x80);
    }
    return 0;
}

/* ---- the panel ---- */

#define TILE_LIFE   0x79                /* 2 x 3 tiles */
#define ATTR_LIFE   0x10
#define ATTR_TEXT   0x20
#define ROW_LIVES   21
#define ROW_TEXT    27

static uint8_t lives_shown, level_shown;

void *view_panel(void)
{
    uint8_t n, k, row, col, v, zero;

    if (lives_shown != g.lives)
        for (n = 0; n != 6; ++n) {
            row = n < 3 ? ROW_LIVES : ROW_LIVES + 3;
            col = 4 + (n < 3 ? n : n - 3) * 2;
            for (k = 0; k != 6; ++k) {
                uint8_t *p = TILE_AT(row + (k >> 1), col + (k & 1));

                p[0] = n < g.lives ? TILE_LIFE + k : 0;
                p[1] = ATTR_LIFE;
            }
        }
    lives_shown = g.lives;
    if (level_shown != g.level) {
        level_shown = g.level;
        v = g.level;
        text[3] = 0;
        text[2] = '0' + v % 10;
        text[1] = v > 9 ? '0' + v / 10 % 10 : ' ';
        text[0] = v > 99 ? '0' + v / 100 : ' ';
        /* the word is the original's */
        for (n = 0; n != 5; ++n)
            score_shown[n] = orig8(0x784B + n);
        for (n = 0; n != 5; ++n) {
            TILE_AT(ROW_TEXT, 4 + n)[0] = score_shown[n];
            TILE_AT(ROW_TEXT, 4 + n)[1] = ATTR_TEXT;
        }
        for (n = 0; text[n] == ' '; ++n)
            ;
        text_tiles(ROW_TEXT, 10, "   ", ATTR_TEXT);
        text_tiles(ROW_TEXT, 10, text + n, ATTR_TEXT);
        if (g.practice)
            text_tiles(ROW_TEXT, 14, "PM", ATTR_TEXT);
        score_shown[0] = 0xFF;
    }
    if (memcmp(score_shown, g.score, 5)) {
        memcpy(score_shown, g.score, 5);
        zero = 1;
        for (n = 0; n != 10; ++n) {
            v = g.score[n >> 1];
            v = n & 1 ? v & 15 : v >> 4;
            if (v || n == 9)
                zero = 0;
            text[n] = zero ? ' ' : '0' + v;
        }
        text[10] = 0;
        text_tiles(ROW_TEXT, 26, text, ATTR_TEXT);
    }
    return 0;
}

/* ---- the calls ---- */

/* A picture with 4 bits for a pixel, to the tiles from `tile` on. */
static void tiles_make(uint8_t picture, uint8_t tile)
{
    static pic_t pic;
    uint8_t w, h, x, y, k;
    const uint8_t *p;
    uint8_t *q;

    pic_get(picture, &pic);
    ZXN_WRITE_MMU3(pic.page);
    ZXN_WRITE_MMU1(PAGE_TILES);
    q = SP_PTR(WIN1 + ((uint16_t)tile << 5));
    w = (uint8_t)pic.w >> 3;
    h = (uint8_t)pic.h >> 3;
    for (y = 0; y != h; ++y)
        for (x = 0; x != w; ++x) {
            p = SP_PTR(WIN3 + pic.off + ((uint16_t)y << 3) * pic.w + (x << 3));
            for (k = 8; k; --k, p += (uint8_t)pic.w - 8) {
                *q++ = p[0] << 4 | (p[1] & 15);
                *q++ = p[2] << 4 | (p[3] & 15);
                *q++ = p[4] << 4 | (p[5] & 15);
                *q++ = p[6] << 4 | (p[7] & 15);
                p += 8;
            }
        }
}

/* The original's letters: a colour for each row, 8 to 15, and a dark edge below. */
static void letters_make(void)
{
    uint8_t c, y, x, v, up, *q;

    ZXN_WRITE_MMU3(PAGE_FONT);
    ZXN_WRITE_MMU1(PAGE_TILES);
    q = SP_PTR(WIN1 + 0x20 * 32);
    for (c = 0; c != 0x3B; ++c) {
        up = 0;
        for (y = 0; y != 8; ++y) {
            v = *SP_PTR(WIN3 + ((uint16_t)c << 3) + y);
            for (x = 4; x; --x) {
                *q = v & 0x80 ? (8 + y) << 4 : up & 0x80 ? 0x20 : 0x30;
                *q++ |= v & 0x40 ? 8 + y : up & 0x40 ? 2 : 3;
                v <<= 2;
                up <<= 2;
            }
            up = *SP_PTR(WIN3 + ((uint16_t)c << 3) + y);
        }
    }
}

void *view_start(void)
{
    ZXN_WRITE_REG(NR_DISPLAY, 0);
    ZXN_WRITE_MMU1(PAGE_OWN);
    ZXN_WRITE_MMU3(PAGE_TILES);
    memcpy(SP_PTR(WIN3), SP_PTR(WIN1 + OWN_TILES), 1024);
    memset(TMAP, 0, 2560);
    letters_make();
    tiles_make(PIC_TITLE_LOGO, 0x80);
    tiles_make(PIC_TITLE_FACE, 0x60);
    tiles_make(PIC_TITLE_LIFE, TILE_LIFE);
    palette_put(RPC_SELECT_TILEMAP_PALETTE_0, 0, 0, P_TITLE);
    ZXN_WRITE_REG(NR_TILE_CLEAR, 3);                             /* the clear colour of a tile */
    ZXN_WRITE_REG(NR_TILE_MAP, 0x00);          /* 0x4000 */
    ZXN_WRITE_REG(NR_TILE_SHAPES, 0x20);  /* 0x6000 */
    ZXN_WRITE_REG(NR_ULA, 0x80);               /* no ULA picture */
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 0x0F);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_TILEMAP, 159);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_TILEMAP, 255);
    ZXN_WRITE_REG(NR_TILEMAP, 0x81);           /* 40 x 32, over the ULA */
    ZXN_WRITE_REG(NR_LAYER2, 0x10);           /* 320 x 256 */
    ZXN_WRITE_REG(REG_LAYER_2_RAM_BANK, PAGE_LAYER2 >> 1);
    ZXN_WRITE_REG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_WRITE_REG(REG_FALLBACK_COLOR, 0);
    sp_spr_transparency_set(3);
    sp_spr_clip_set(LEFT / 2, CLIP_RIGHT, TOP, CLIP_LOW);
    /* The sprite with the lowest number is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER | RSLS_ENABLE_SPRITES_CLIPING_OVER_BORDER | RSLS_LAYER_PRIORITY_SLU | 0x40);
    view_hide();
    return 0;
}

static void nobody(void)
{
    uint8_t n;

    for (n = 0; n != SEEN; ++n) {
        seen[n].on = 0;
        seen[n].picture = 0;
    }
}

void *view_hide(void)
{
    uint8_t n;

    view_ready = 0;
    ZXN_WRITE_REG(NR_DISPLAY, 0);
    for (n = 0; n != SEEN * EACH; ++n)
        sprites[n * 5 + 3] = 0x40;
    sprites_send();
    return 0;
}

void *view_level(void)
{
    uint8_t n, theme;

    view_hide();
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, LEFT / 2);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, CLIP_RIGHT);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, TOP);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, CLIP_LOW);
    ZXN_WRITE_MMU1(PAGE_OWN);
    memcpy(TMAP, SP_PTR(WIN1 + OWN_MAP), 2560);
    lives_shown = level_shown = 0xFF;
    view_panel();
    ZXN_WRITE_MMU3(PAGE_ORIG);
    n = *SP_PTR(level.rows + 3);
    theme = n == 0x60 ? 1 : n == 0x68 ? 2 : 0;
    palette_put(RPC_SELECT_LAYER_2_PALETTE_0, 0, 192, P_WORLD);
    palette_put(RPC_SELECT_LAYER_2_PALETTE_0, 192, 32, P_THEMES + ((uint16_t)theme << 6));
    for (n = 0; n != FIGURES; ++n)
        drawn[n].kind = 0;
    world_make();
    nobody();
    window_fill();
    figures_draw();
    figures_get();
    return 0;
}

void *view_again(void)
{
    uint8_t n;

    for (n = 0; n != FIGURES; ++n)
        if (drawn[n].kind)
            figure_leave(drawn + n);
    nobody();
    window_fill();
    figures_draw();
    figures_get();
    view_panel();
    return 0;
}

void *view_pass(void)
{
    window_move();
    figures_draw();
    figures_get();
    view_panel();
    return 0;
}
