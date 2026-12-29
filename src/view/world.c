/* The level as one picture, in columns: the night, the walls, and what stands there. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "view/inside.h"

/* The wall of the level: 32 columns of 64 bytes, in main memory below the tilemap's
 * end. It repeats from side to side. */
#define WALL SP_PTR(0x4C00)

static uint8_t wall_picture;

/* The shape n with its left edge at `left` and its bottom row at `height`. */
void world_piece(uint8_t n, int16_t left, int16_t height, uint8_t mirror)
{
    const shape_t *s = shapes + n;
    uint16_t row = WORLD_ROWS - height - s->h, x = left;
    uint8_t k, c;
    const uint8_t *p = SP_PTR(WIN3 + s->off);

    ZXN_WRITE_MMU3(s->page);
    put_step = s->w;
    put_rows = s->h;
    for (k = 0; k != s->w; ++k, ++x) {
        c = (uint8_t)(x >> 3);
        if (c >= WORLD_COLUMNS)
            continue;
        ZXN_WRITE_MMU1(COLUMN_PAGE(c));
        put_to = SP_PTR(WIN1) + COLUMN_AT(c) + ((uint16_t)((uint8_t)x & 7) << 7) * 3 + row;
        put_from = p + (mirror ? (uint8_t)(s->w - 1 - k) : k);
        column_put();
    }
}

/* The wall, the floor before it and the bricks under it. */
static void wall_make(void)
{
    const shape_t *s;
    uint8_t x, y, *q;

    for (x = 0; x != 32; ++x) {
        q = WALL + ((uint16_t)x << 6);
        s = shapes + wall_picture;
        ZXN_WRITE_MMU3(s->page);
        for (y = 0; y != 40; ++y)
            *q++ = *SP_PTR(WIN3 + s->off + ((uint16_t)y << 4) + (x & 15));
        ZXN_WRITE_MMU3(PAGE_OWN);
        for (y = 0; y != 16; ++y)
            *q++ = *SP_PTR(WIN3 + OWN_CARPET + ((uint16_t)y << 5) + x);
        s = shapes + 0xB4;
        ZXN_WRITE_MMU3(s->page);
        for (y = 0; y != 8; ++y)
            *q++ = *SP_PTR(WIN3 + s->off + ((uint16_t)y << 5) + x);
    }
}

void world_bare(uint8_t column, uint8_t floor)
{
    uint8_t c, x;
    uint16_t row = (uint16_t)(5 - floor) * 64 + 40;

    for (c = column; c != (uint8_t)(column + 2); ++c) {
        ZXN_WRITE_MMU1(COLUMN_PAGE(c));
        for (x = 0; x != 8; ++x)
            sp_dma_copy(WALL + ((uint16_t)((c & 3) << 3 | x) << 6) + 40, SP_PTR(WIN1) + COLUMN_AT(c) + (uint16_t)x * 384 + row, 16);
    }
}

/* A character of the night, over all floors. OWN_STARS has 4 bytes for each character:
 * the row of a star and its column and colour, twice. */
static void night(uint8_t c)
{
    uint8_t x, *q = SP_PTR(WIN1) + COLUMN_AT(c);
    const uint8_t *star = SP_PTR(WIN3 + OWN_STARS) + ((uint16_t)c << 2);

    ZXN_WRITE_MMU1(COLUMN_PAGE(c));
    ZXN_WRITE_MMU3(PAGE_OWN);
    for (x = 0; x != 8; ++x)
        sp_dma_copy(SP_PTR(WIN3 + OWN_SKY), q + (uint16_t)x * 384, WORLD_ROWS);
    for (x = 0; x != 2; ++x, star += 2)
        if (star[1])
            q[(uint16_t)(star[1] & 7) * 384 + star[0]] = 184 + (star[1] >> 3 & 3);
}

/* The bricks of the roof's edge, over the night. */
static void edge(uint8_t c, uint16_t row)
{
    uint8_t x;

    ZXN_WRITE_MMU1(COLUMN_PAGE(c));
    for (x = 0; x != 8; ++x)
        sp_dma_copy(WALL + ((uint16_t)((c & 3) << 3 | x) << 6) + 56, SP_PTR(WIN1) + COLUMN_AT(c) + (uint16_t)x * 384 + row + 56, 8);
}

static uint16_t map;                    /* the map of the floor: [x][picture] */

/* The original's bytes, in the page that the rules use. */
static uint8_t from(uint16_t a)
{
    ZXN_WRITE_MMU3(PAGE_ORIG);
    return *SP_PTR(a);
}

static uint8_t is_gone(uint8_t floor, uint8_t column)
{
    uint8_t n;

    for (n = 0; n != sizeof g.taken; n += 2)
        if (g.taken[n] == floor && g.taken[n + 1] == column)
            return 1;
    return 0;
}

static void floor_make(uint8_t n)
{
    uint16_t record = level.rows + ((uint16_t)n << 3), row = (uint16_t)(5 - n) * 64, p;
    uint8_t c, x, picture, flags, first = 0, last = 0, roof;
    int16_t left, height;

    map = from(record) | (uint16_t)from(record + 1) << 8;
    roof = !from(record + 3);
    if (!roof) {
        /* the wall is between the first and the last wall of bricks */
        for (p = map; (x = from(p)) != 0xFF; p += 2)
            if (from(p + 1) == PICTURE_WALL) {
                if (!first)
                    first = x;
                last = x + 1;
            }
        for (c = first; c <= last; ++c) {
            ZXN_WRITE_MMU1(COLUMN_PAGE(c));
            for (x = 0; x != 8; ++x)
                sp_dma_copy(WALL + ((uint16_t)((c & 3) << 3 | x) << 6), SP_PTR(WIN1) + COLUMN_AT(c) + (uint16_t)x * 384 + row, 64);
        }
    } else
        for (c = 12; c != WORLD_COLUMNS - 12; ++c)
            edge(c, row);
    for (p = map; (x = from(p)) != 0xFF; p += 2) {
        picture = from(p + 1);
        if (!(picture & 0x80))
            picture = -picture;
        if (!shapes[picture].w || (picture == PICTURE_SNACK && is_gone(n, x + 1)))
            continue;
        flags = FLAGS(picture);
        if (picture == PICTURE_SAVED)
            picture = 0x83 + (g.level < 6 ? g.level : 5);
        left = (int16_t)x << 3;
        height = ((int16_t)n << 6) + ((flags & 12) << 1);
        world_piece(picture, left, height, 0);
        if ((flags & 3) + 1 != shapes[picture].w >> 3)
            world_piece(picture, left + shapes[picture].w, height, 1);
    }
}

void world_make(void)
{
    uint8_t n;

    wall_picture = from(level.rows + 2);
    wall_make();
    for (n = 0; n != WORLD_COLUMNS; ++n)
        night(n);
    /* the roof is the floor with no colour of its wall */
    for (n = 0; ; ++n) {
        floor_make(n);
        if (!from(level.rows + ((uint16_t)n << 3) + 3))
            break;
    }
}
