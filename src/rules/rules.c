#include <stdint.h>

#include "rules.h"

/* WITH_FAULTS puts the faults of the original back (docs/map.md has them). Only
 * test/rules/run.py builds with it, to compare all other rules with the original. */

/* Tables of the original. */
#define LEVELS 0x6290           /* 8 records of 14 bytes */
#define DEADLY 0x628E           /* the picture that takes a life on touch */
#define WIDTHS MOVED_WIDTHS     /* the width of each picture from 0x80, every 4 bytes */
#define TWICE 0x6280            /* pictures that stand twice, the second mirrored; then the figures */
#define HEIGHTS 0x625E          /* pairs: up to this picture, twice the characters above the ground */
#define COLOURS 0x626D          /* pairs: up to this picture, the attribute */
#define GHOST_KINDS 0x6D3C      /* a pointer for each ghost */
#define SCRIPT_JUMP 0x7485
#define SCRIPT_LEAP 0x74B6
#define SCRIPT_PUNCH 0x74E6
#define SCRIPT_LOST 0x737F
#define SCRIPT_DOOR MOVED_DOOR
#define SCRIPT_FRAME MOVED_FRAME
#define FRAME_BUMP 0x7171

/* What a script byte does. The rest are frames. */
#define S_END 0x5E
#define S_UP 0x2B
#define S_DOWN 0x2D
#define S_MOVE 0x73
#define S_LOOP 0x28             /* the start of a ghost's way of moving */
#define S_AGAIN 0x29            /* back to S_LOOP */
#define S_CLIMB 0x25            /* the start of its way down a hole */
#define S_CLIMB_AGAIN 0x26
#define S_MIRROR 0x21
#define S_SPRING 0x56           /* the frame that makes a sound */

/* What the player does when the next pass starts. */
enum { AT_START, AT_IDLE, AT_BUMP, AT_WALK_TO, AT_FALL, AT_FALLING, AT_STAIRS, AT_STAIRS_STEP, AT_STAIRS_WAIT, AT_SCRIPT };
/* What a script checks before each of its frames. */
enum { CHECK_NONE, CHECK_WAY, CHECK_PUNCH, CHECK_LOST };
/* What a thing does in a pass. */
enum { DOES_FIRST, DOES_SAVED, DOES_SNACK, DOES_OPEN_WAIT, DOES_WAIT, DOES_ANIMATE, DOES_ENTER, DOES_MOVE };

static uint8_t at, after, bumps;
static int16_t goal;
static uint8_t rest;            /* passes until the player can jump or climb again */
static int16_t back;            /* where a leap began: a life lost in it goes on from there. 0: none */
static uint16_t script;
static uint8_t check, moving, stairs;
static uint8_t over;            /* the pass ends here */
static uint8_t figure_wait;     /* the first wait of a new figure */
static uint8_t figures_free, ghosts_free;
static uint8_t floor_number;

/* ---- the map ---- */

void rules_floor(int16_t y)
{
    floor_number = (uint16_t)y >> 6;
    floor_map = AW(level.rows + (uint16_t)floor_number * 8);
}

/* The address of the last entry at or before a character column. */
static uint16_t entry_at(uint8_t column)
{
    uint16_t p = floor_map;

    do
        p += 2;
    while (column >= A(p));
    return p - 2;
}

/* The same, without the pictures that only stand behind. */
static uint16_t solid_at(uint8_t column)
{
    uint16_t p = entry_at(column);

    while (!(A(p + 1) & 0x80))
        p -= 2;
    return p;
}

/* How far column `dx` pixels from the player is into the solid entry in *p. */
static uint8_t ahead(int8_t dx, uint16_t *p)
{
    uint8_t column = (uint16_t)(g.x + dx) >> 3;

    *p = solid_at(column);
    return column - A(*p);
}

static uint8_t is_taken(uint8_t row, uint8_t column)
{
    uint8_t n;

    for (n = 0; n < sizeof g.taken; n += 2)
        if (g.taken[n] == row && g.taken[n + 1] == column)
            return 1;
    return 0;
}

/* ---- the lists ---- */

static thing_t *take(thing_t *all, uint8_t *list, uint8_t *unused)
{
    uint8_t n = *unused;
    thing_t *t = all + n;

    if (n == NONE)
        return 0;
    *unused = t->next;
    t->next = *list;
    *list = n;
    t->y = t->x = 0;
    t->picture = t->mask = t->mirror = t->wait = t->count = t->shown = 0;
    t->script = t->points = 0;
    t->dx = 0;
    return t;
}

static uint8_t chain(thing_t *all, uint8_t count)
{
    uint8_t n;

    for (n = 0; n < count; ++n) {
        all[n].next = n ? n - 1 : NONE;
        all[n].kind = 0;
    }
    return count - 1;
}

/* ---- what comes into view ---- */

/* The floor of rules_floor has the figure at entry p in view: make it, once. */
static void figure_seen(uint16_t p)
{
    uint8_t picture = A(p + 1), flags, n;
    int16_t x, y;
    thing_t *t;

    if (!(picture & 0x80))
        picture = -picture;
    flags = FLAGS(picture);
    if (!(flags & 0x80))
        return;
    if (picture == PICTURE_SNACK && is_taken(floor_number, A(p) + 1))
        return;
    x = (int16_t)(A(p) + (((flags & 3) + 1) >> 1)) << 3;
    y = (int16_t)floor_number << 6;
    for (n = g.figures; n != NONE; n = g.figure[n].next)
        if (g.figure[n].x == x && (g.figure[n].y & ~63) == y)
            return;
    t = take(g.figure, &g.figures, &figures_free);
    if (!t)
        return;
    t->kind = picture;
    t->does = DOES_FIRST;
    t->x = x;
    t->y = y + ((flags & 12) << 1);
    t->wait = figure_wait;
}

/* One new column of the window, on both of its floors. */
static void column_seen(int16_t x)
{
    uint8_t n, column = (uint16_t)x >> 3, picture;
    uint16_t p;

    for (n = 0; n < 2; ++n) {
        rules_floor(g.y - 8 + ((int16_t)n << 6));
        p = entry_at(column);
        picture = A(p + 1);
        if (!(picture & 0x80))
            picture = -picture;
        if ((uint8_t)(column - A(p)) <= (FLAGS(picture) & 3))
            figure_seen(p);
    }
}

/* One new row of the window, at height y. */
static void row_seen(int16_t y)
{
    int16_t left = g.x - 0x80, first;
    uint8_t picture, flags, row = y & 63, low, high;
    uint16_t p;

    rules_floor(y);
    for (p = entry_at((uint16_t)left >> 3); ; p += 2) {
        first = (int16_t)A(p) << 3;
        if (first >= left + 256)
            break;
        picture = A(p + 1);
        if (!(picture & 0x80))
            picture = -picture;
        flags = FLAGS(picture);
        low = (flags & 12) << 1;
        high = picture == PICTURE_SNACK ? 16 : picture == PICTURE_SAVED ? 40 : 64;
        if (first + (((flags & 3) + 1) << 3) > left && row >= low && row < low + high)
            figure_seen(p);
    }
}

/* Moves the player by a character, and the window with it. */
static void move(void)
{
    switch (g.direction) {
    case GO_LEFT:
        g.x -= 8;
        column_seen(g.x - 0x80);
        break;
    case GO_RIGHT:
        g.x += 8;
        column_seen(g.x + 0x78);
        break;
    case GO_DOWN:
        if (g.y == 8)
            break;
        g.y -= 8;
        row_seen(g.y - 8);
        break;
    case GO_UP:
        g.y += 8;
        row_seen(g.y + 0x70);
    }
}

/* ---- score and lives ---- */

static uint8_t bcd(uint8_t *to, uint8_t add, uint8_t carry)
{
    uint8_t low = (*to & 15) + (add & 15) + carry;
    uint8_t high = (*to >> 4) + (add >> 4);

    if (low > 9) {
        low -= 10;
        ++high;
    }
    carry = high > 9;
    if (carry)
        high -= 10;
    *to = high << 4 | low;
    return carry;
}

void rules_score(uint16_t points)
{
    uint8_t carry = bcd(&g.score[4], (uint8_t)points, 0);

    carry = bcd(&g.score[3], points >> 8, carry);
    carry = bcd(&g.score[2], 0, carry);
    carry = bcd(&g.score[1], 0, carry);
    bcd(&g.score[0], 0, carry);
}

static uint8_t life(void)
{
    if (g.lives >= 6)
        return 0;
    ++g.lives;
    return 1;
}

/* ---- the things ---- */

#define FAR 255                 /* on another floor */
#define FAR_X 254

static uint8_t facing_it;       /* near(): the player looks at it */

/* The distance to the player. */
static uint8_t near(const thing_t *t)
{
    int16_t d = g.y - t->y;
    uint8_t left;

    facing_it = 0;
    if (d < 0)
        d = -d;
    if (d >= 0x21)
        return FAR;
    d = g.x - t->x;
    left = 0x80;
    if (d < 0) {
        d = -d;
        left = 0;
    }
    if (d > 255)
        return FAR_X;
    facing_it = left == g.facing;
    return d;
}

/* Out of the window and its surroundings: the thing ends. */
static uint8_t gone(thing_t *t)
{
    int16_t d = (g.y & ~63) - (t->y & ~63) + 0x80;

    if (d > 0 && d < 0xC0) {
        d = g.x - t->x + 0x90;
        if (d >= 0 && d < 0x120)
            return 0;
    }
    t->kind = 0;
    return 1;
}

/* A ghost for the floor at height y. With `side`, it comes from beside the window. */
static uint8_t ghost_make(int16_t y, int16_t x, uint16_t list, uint8_t side)
{
    uint8_t n, kind, column, picture;
    uint16_t p;
    thing_t *t;

    if (g.mode >= 3 || ghosts_free == NONE)
        return 0;
    p = list - 1;
    for (n = rules_random(7) + 1; n; --n)
        if (A(++p) == 0xFF)
            p = list;
    kind = A(p);
    if (!(kind & 0x7F))
        return 0;
    p = AW(GHOST_KINDS + ((uint16_t)(kind & 0x7F) << 1));
    t = take(g.ghost, &g.ghosts, &ghosts_free);
    t->does = DOES_ENTER;
    t->wait = 4;
    t->points = AW(p);
    t->dx = A(p + 2);
    t->kind = A(p + 3);
    if ((t->kind & 15) == 1 && kind & 0x80)
        t->kind = (t->kind & 0xF0) | 4;
    y = (y & ~63) + 8 + A(p + 4);
    t->script = p + 5;
    if (side) {
        t->wait = 1;
        if ((t->kind & 15) == 4) {
            y += 64;
            if ((uint8_t)(y >> 6) > level.floors - 1)
                t->kind = 0;
        }
    }
    if (!t->kind) {
        /* The original leaves the ghost at once, with its place not set. */
        return 0;
    }
    t->y = y;
    t->x = x;
    rules_floor(y);
    if (g.x < x)
        t->dx = -t->dx;
    column = (uint16_t)(x + 8) >> 3;
    p = solid_at(column);
    if ((uint8_t)(column - A(p)) < 5) {
        picture = A(p + 1);
        if (picture == PICTURE_WALL || (picture >= 0xBB && picture < 0xBF))
            t->kind = 0;
    }
    return t->kind;
}

/* Every few seconds a ghost comes from the left or the right, in turn. */
static void ghost_from_side(void)
{
    if (--g.spawn_wait)
        return;
    g.spawn_wait = level.delay - rules_random(15);
    g.spawn_side ^= 1;
    if (!ghost_make(g.y, g.x + (g.spawn_side ? 0x90 : -0x90), level.side_list, 1))
        g.spawn_wait = 5;
}

/* A door or a picture on the wall: it opens, and a ghost comes out. */
static void opener(thing_t *t)
{
    uint8_t picture;

    if (t->does == DOES_WAIT) {
        if (gone(t))
            return;
        if (t->wait) {
            --t->wait;
            return;
        }
        t->wait = level.delay - rules_random(7);
        if (near(t) == FAR) {
            if (t->count--)
                return;
            t->count = 4;
        }
        if (!ghost_make(t->y, t->x, level.door_list, 0))
            return;
        g.sound = 2;
        t->script = t->kind == PICTURE_DOOR ? SCRIPT_DOOR : SCRIPT_FRAME;
        t->does = DOES_ANIMATE;
    }
    picture = A(t->script);
    if (picture == S_END) {
        t->does = DOES_WAIT;
        return;
    }
    ++t->script;
    t->picture = picture;
}

static void saved(thing_t *t)
{
    uint8_t d, n;

    if (gone(t))
        return;
    d = near(t);
    if (!d) {
        g.mode = MODE_SAVED;
        life();
        n = g.level < 6 ? g.level : 5;
        rules_score((uint16_t)n << 12);
        over = 1;
        return;
    }
    if (++t->count & 1) {
        n = g.level < 6 ? g.level : 5;
        t->picture = 0x83 + n;
        t->mirror ^= 0x80;
    }
}

static void snack(thing_t *t)
{
    uint8_t n;

    if (gone(t) || near(t))
        return;
    g.sound = 8;
#ifdef WITH_FAULTS
    for (n = 0; n < 8; ++n)
        if (g.taken[n] == 0xFF)
            break;
#else
    for (n = 0; n < sizeof g.taken - 2 && g.taken[n] != 0xFF; n += 2)
        ;
#endif
    g.taken[n] = (uint16_t)t->y >> 6;
    g.taken[n + 1] = (uint16_t)t->x >> 3;
    if (!life())
        rules_score(0x1000);
    t->kind = 0;
}

static void figure_pass(thing_t *t)
{
    if (t->does == DOES_FIRST) {
        t->does = t->kind == PICTURE_SAVED ? DOES_SAVED : t->kind == PICTURE_SNACK ? DOES_SNACK : DOES_OPEN_WAIT;
    }
    switch (t->does) {
    case DOES_SAVED:
        saved(t);
        break;
    case DOES_SNACK:
        snack(t);
        break;
    case DOES_OPEN_WAIT:
        if (--t->wait)
            break;
        if (t->kind == PICTURE_FRAME)
            t->y += 16;
        t->does = DOES_WAIT;
        /* fall through */
    default:
        opener(t);
    }
}

/* Goes back from p to a mark of the script. */
static uint16_t back_to(uint16_t p, uint8_t mark)
{
    while (A(p) != mark)
        --p;
    return p;
}

static uint16_t on_to(uint16_t p, uint8_t mark)
{
    while (A(p) != mark)
        ++p;
    return p + 1;
}

/* A ghost that goes down through gaps and stairs to the player's floor.
 * 1: it climbs in this pass and does not walk. */
static uint8_t climbs(thing_t *t)
{
    uint8_t column, picture;
    uint16_t p;

    if ((t->kind & 7) != 4)
        return 0;
    if ((t->y & 63) == 8) {
        if (((uint8_t)t->y & 0xC0) == ((uint8_t)g.y & 0xC0))
            return 0;
        column = (uint16_t)(t->x - 16) >> 3;
        p = solid_at(column);
        if (A(p) != column)
            return 0;
        picture = A(p + 1);
        if (picture != PICTURE_GAP && picture != PICTURE_STAIRS_DOWN)
            return 0;
        t->script = on_to(t->script, S_CLIMB);
    }
    t->kind |= 8;
    t->y -= 8;
    if ((t->y & 63) == 8) {
        t->kind &= ~8;
        t->script = back_to(t->script, S_LOOP);
        if (t->dx < 0)
            t->dx = -t->dx;
        if (g.x < t->x)
            t->dx = -t->dx;
    }
    return 1;
}

/* 1: this ghost cannot hurt the player as they are now. */
static uint8_t is_safe(const thing_t *t)
{
    switch (t->kind & 7) {
    case 1:
    case 4:
        return 0;
    case 2:
        return g.frame == 0x13;
    case 3:
        return g.jump >= 16;
    }
    return 1;
}

static void ghost_step(thing_t *t)
{
    uint16_t p = t->script;
    uint8_t c, d, column, facing;
    int8_t step;

    for (;;) {
        c = A(p++);
        switch (c) {
        case 0:
            t->kind = 0;
            return;
        case S_MIRROR:
        case S_LOOP:
        case S_CLIMB:
            continue;
        case S_AGAIN:
            p = back_to(p - 1, S_LOOP);
            continue;
        case S_CLIMB_AGAIN:
            p = back_to(p - 1, S_CLIMB);
            continue;
        case S_UP:
            t->y = (t->y & ~255) | (uint8_t)(t->y + 8);
            continue;
        case S_DOWN:
            t->y = (t->y & ~255) | (uint8_t)(t->y - 8);
            continue;
        case S_SPRING:
            g.sound = 9;
        }
        t->picture = c;
        t->mask = A(p);
        ++p;
        t->script = p;
        c = A(p - 3) == S_MIRROR;
        if (!c && t->kind & 0x80)
            t->mirror = 0;
        else
            t->mirror = ((c ? 0x80 : 0) ^ (uint8_t)t->dx) & 0x80;
        if (!t->dx)
            break;
        if (!climbs(t)) {
            t->x += t->dx;
            step = t->dx < 0 ? -0x18 : 0x10;
            column = (uint16_t)(t->x + step) >> 3;
            p = solid_at(column);
            if (A(p) == column && A(p + 1) == PICTURE_WALL)
                t->dx = -t->dx;
        }
        if (g.mode != 8) {
            d = near(t);
            facing = facing_it;
            if (d >= 0x19)
                break;
            c = t->kind & 15;
            if (!facing || (c != 1 && c != 4) || (g.frame != 0x0D && g.frame != 0x0E)) {
                if (d < 9 && !is_safe(t) && g.mode == MODE_PLAY)
                    g.mode = MODE_HIT;
                break;
            }
            g.sound = (t->kind >> 4 & 7) | 0x80;
            rules_score(t->points);
        }
        /* The end of this ghost is after the loop of its script, if it has one. */
        p = on_to(back_to(t->script, S_LOOP), S_AGAIN);
        if (A(p) == S_AGAIN)
            break;
        t->dx = 0;
    }
    if (!gone(t))
        t->shown = 1;
}

static void ghost_pass(thing_t *t)
{
    uint8_t n, kind, d;
    const thing_t *o;

    t->shown = 0;
    if (t->does == DOES_ENTER) {
        if (--t->wait)
            return;
        t->wait = 1;
        t->does = DOES_MOVE;
        if ((t->kind & 7) == 1)
            for (n = g.ghosts; n != NONE; n = o->next) {
                o = g.ghost + n;
                kind = o->kind & 7;
                if ((kind != 2 && kind != 3) || (o->dx ^ t->dx) & 0x80)
                    continue;
#ifndef WITH_FAULTS
                if ((o->y ^ t->y) & ~63)
                    continue;                       /* it is on another floor */
#endif
                d = (uint8_t)t->x - (uint8_t)o->x;
                if (!(t->dx & 0x80))
                    d = -d;
                if (d < 0x20) {
                    t->dx = -t->dx;
                    break;
                }
            }
    }
    rules_floor(t->y);
    ghost_step(t);
}

static void things_pass(void)
{
    uint8_t *link, n;
    thing_t *t;

    for (link = &g.figures; (n = *link) != NONE; ) {
        t = g.figure + n;
        if (!t->kind) {
            *link = t->next;
            t->next = figures_free;
            figures_free = n;
            continue;
        }
        figure_pass(t);
        if (over)
            return;
        link = &t->next;
    }
    for (link = &g.ghosts; (n = *link) != NONE; ) {
        t = g.ghost + n;
        if (!t->kind) {
            *link = t->next;
            t->next = ghosts_free;
            ghosts_free = n;
            continue;
        }
        ghost_pass(t);
        link = &t->next;
    }
}

/* ---- the player ---- */

/* The frame of this pass, and what the player does in the next one. */
static void show(uint8_t frame, uint8_t next)
{
    at = next;
    g.frame = frame;
    if (g.direction == GO_RIGHT)
        g.facing = 0;
    else if (g.direction == GO_LEFT)
        g.facing = 0x80;
    things_pass();
    over = 1;
}

static void walk_to(uint8_t column, uint8_t then)
{
    goal = (int16_t)column << 3;
    after = then;
    at = AT_WALK_TO;
}

static uint8_t walk_frame(void)
{
    return g.frame + 1 < 7 ? g.frame + 1 : 1;
}

/* Over a gap: 1, and the player goes to its middle and falls. */
static uint8_t falls(void)
{
    uint16_t p;

    if (ahead(0, &p) >= 5 || A(p + 1) != PICTURE_GAP)
        return 0;
    walk_to(A(p) + 2, AT_FALL);
    return 1;
}

/* A wall or a skull in the way. 1: the player stops here. */
static uint8_t stopped(void)
{
    uint16_t p;
    uint8_t d, edge;

    if (!ahead(g.direction == GO_LEFT ? -0x18 : 0x10, &p) && A(p + 1) == PICTURE_WALL) {
        g.jump = 0;
        g.blocked = g.direction;
        bumps = 2;
        at = AT_BUMP;
        return 1;
    }
    if (g.jump >= 8)
        return 0;
    if (g.direction == GO_LEFT) {
        edge = 4;
        d = ahead(0, &p);
    } else {
        edge = 0;
        d = ahead(0x10, &p);
    }
    if (d >= 5 || A(p + 1) != A(DEADLY))
        return 0;
    if (d != edge) {
        g.mode = MODE_HIT;
        return 0;
    }
    g.jump = 0;
    bumps = 1;
    at = AT_BUMP;
    return 1;
}

static void run_script(uint16_t p, uint8_t c)
{
    script = p;
    check = c;
    moving = 0;
    at = AT_SCRIPT;
}

/* At stairs of this kind: 1, and the player goes to them. */
static uint8_t takes_stairs(uint8_t picture)
{
    uint16_t p;

    if (ahead(0, &p) >= 4 || A(p + 1) != picture)
        return 0;
    stairs = picture == PICTURE_STAIRS_UP ? GO_UP : GO_DOWN;
    walk_to(A(p) + 2, AT_STAIRS);
    return 1;
}

static void starts(void)
{
    uint8_t way;

    back = 0;
    if (rest)
        --rest;
    way = 0;
    if ((g.y & 63) == 8) {
        if (g.keys & KEY_FIRE) {
            g.sound = 5;
            run_script(SCRIPT_PUNCH, CHECK_PUNCH);
            return;
        }
        if (!(g.keys & KEY_DOWN))
            way = g.keys & KEY_LEFT ? GO_LEFT : g.keys & KEY_RIGHT ? GO_RIGHT : 0;
        else if (takes_stairs(PICTURE_STAIRS_DOWN))
            return;
        else {
            if (rest)
                at = AT_IDLE;
            else
                show(0x13, AT_START);
            return;
        }
    }
    if (!way) {
        at = AT_IDLE;
        if (!(g.keys & KEY_UP) || takes_stairs(PICTURE_STAIRS_UP) || rest)
            return;
        if (g.keys & KEY_DOWN)
            show(0x13, AT_START);
        else
            run_script(SCRIPT_JUMP, CHECK_NONE);
        return;
    }
    if (g.blocked == way) {
        at = AT_IDLE;
        return;
    }
    g.blocked = 0;
    g.direction = way;
    if (!rest && g.keys & KEY_UP) {
        if (takes_stairs(PICTURE_STAIRS_UP))
            return;
        back = g.x;
        run_script(SCRIPT_LEAP, CHECK_WAY);
        return;
    }
    if (stopped() || falls())
        return;
    move();
    show(walk_frame(), AT_START);
}

static void script_step(void)
{
    uint8_t c = A(script++);

    switch (c) {
    case S_END:
        if (!falls())
            at = AT_START;
        return;
    case S_UP:
        g.jump += 8;
        return;
    case S_DOWN:
        g.jump -= 8;
        return;
    case S_MOVE:
        moving ^= 1;
        return;
    }
    switch (check) {
    case CHECK_WAY:
        if (stopped())
            return;
        break;
    case CHECK_PUNCH:
        if (!(g.keys & KEY_FIRE)) {
            at = AT_START;
            return;
        }
        if (g.keys & KEY_LEFT)
            g.direction = GO_LEFT;
        else if (g.keys & KEY_RIGHT)
            g.direction = GO_RIGHT;
        break;
    case CHECK_LOST:
        if (++g.mode >= MODE_LOST) {
            if (back)
                g.x = back;
            if (!g.lives)
                g.mode = MODE_OVER;
            over = 1;
            return;
        }
    }
    if (moving)
        move();
    show(c, AT_SCRIPT);
}

static void player_pass(void)
{
    over = 0;
    while (!over)
        switch (at) {
        case AT_START:
            starts();
            break;
        case AT_IDLE:
            if (!falls())
                show(0x0B, AT_START);
            break;
        case AT_BUMP:
            if (bumps--)
                show(A(FRAME_BUMP), AT_BUMP);
            else
                at = AT_IDLE;
            break;
        case AT_WALK_TO:
            if (g.x == goal) {
                at = after;
                break;
            }
            g.direction = goal < g.x ? GO_LEFT : GO_RIGHT;
            move();
            show(walk_frame(), AT_WALK_TO);
            break;
        case AT_FALL:
            g.mode = MODE_FALL;
            back = 0;
            g.direction = GO_DOWN;
            move();
            show(7, AT_FALLING);
            break;
        case AT_FALLING:
            if ((g.y & 63) == 8) {
                g.mode = MODE_PLAY;
                at = AT_IDLE;
                break;
            }
            move();
            show(7, AT_FALLING);
            break;
        case AT_STAIRS:
            rest = 4;
            g.frame = 9;
            at = AT_STAIRS_STEP;
            break;
        case AT_STAIRS_STEP:
            g.direction = stairs;
            move();
#ifndef WITH_FAULTS
            rules_floor(g.y);                       /* the way on is that of the player's floor */
#endif
            if ((g.y & 63) == 8) {
                at = AT_IDLE;
                break;
            }
            show(g.frame ^ 3, AT_STAIRS_WAIT);
            break;
        case AT_STAIRS_WAIT:
            if (g.keys & KEY_UP)
                stairs = GO_UP;
            else if (g.keys & KEY_DOWN)
                stairs = GO_DOWN;
            else {
                show(g.frame, AT_STAIRS_WAIT);
                break;
            }
            at = AT_STAIRS_STEP;
            break;
        case AT_SCRIPT:
            script_step();
        }
}

void *rules_pass(void)
{
    if (g.mode == MODE_HIT) {
        --g.lives;
        g.sound = 0x86;
        g.jump = 16;
        g.direction = g.facing ? GO_LEFT : GO_RIGHT;
        run_script(SCRIPT_LOST, CHECK_LOST);
    } else {
        ghost_from_side();
        rules_floor(g.y);
    }
    player_pass();
    return 0;
}

/* ---- the start ---- */

void *rules_start(void)
{
    uint16_t p;
    uint8_t n;
    int16_t x;

    if (g.mode == MODE_OVER) {
        g.lives = 8;
        g.level = g.practice;
        if (!g.practice) {
            g.lives = 5;
            g.level = 1;
        }
        for (n = 0; n < 5; ++n)
            g.score[n] = 0;
    }
    n = g.level - 1;
    if (n >= 8)
        n = (n & 3) + 4;
    p = LEVELS + 14 * (uint16_t)n;
    level.rows = AW(p);
    level.y = AW(p + 2);
    level.x = AW(p + 4);
    level.door_list = AW(p + 6);
    level.side_list = AW(p + 8);
    level.panel = A(p + 10);
    level.floors = A(p + 12);
    level.delay = A(p + 13);
    if (g.mode >= MODE_SAVED) {
#ifdef WITH_FAULTS
        for (n = 0; n < 10; ++n)
#else
        for (n = 0; n < sizeof g.taken; ++n)
#endif
            g.taken[n] = 0xFF;
        g.x = level.x;
        g.y = level.y;
    }
    g.mode = MODE_PLAY;
    g.y = (g.y & ~63) + 8;
    g.jump = 0;
    g.blocked = 0;
    g.figures = g.ghosts = NONE;
    figures_free = chain(g.figure, FIGURES);
    ghosts_free = chain(g.ghost, GHOSTS);
    figure_wait = 30;
    x = g.x - 0x80;
    for (n = 0; n < 32; ++n) {
        column_seen(x);
        x += 8;
    }
    figure_wait = 1;
    g.direction = GO_RIGHT;
    at = AT_START;
    return rules_pass();
}

/* Gives each picture up to a limit, from a table of pairs, some bits of its flags. */
static void flag_pairs(uint16_t p, uint8_t colours)
{
    uint8_t n = 0x80, v;

    for (; A(p) != 0xFF; p += 2) {
        v = A(p + 1);
        v = colours ? v << 4 : v >> 1;
        for (; n < A(p); ++n)
            FLAGS(n) |= v;
    }
}

void *rules_init(void)
{
    uint8_t n;
    uint16_t p;

    for (n = 0; n < sizeof picture_flags; ++n)
        picture_flags[n] = A(WIDTHS + 4 * (uint16_t)n) - 1;
    for (p = TWICE; A(p) != 0xFF; ++p)
        FLAGS(A(p)) = FLAGS(A(p)) * 2 + 1;
    for (++p; A(p) != 0xFF; ++p)
        FLAGS(A(p)) |= 0x80;
    flag_pairs(HEIGHTS, 0);
    flag_pairs(COLOURS, 1);
    for (n = 0; n < sizeof g.taken; ++n)
        g.taken[n] = 0;
    g.spawn_wait = 5;
    g.spawn_side = 0;
    g.mode = MODE_OVER;
    g.frame = 1;
    rest = 0;
    back = 0;
    return 0;
}
