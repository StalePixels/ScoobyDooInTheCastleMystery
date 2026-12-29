/* The menu: the picture in its frame and the pages that open there, the line of text
 * that goes by, the high scores, and the way from one level to the next.
 *
 * All texts are the original's, from the player's file. In them 0x16 has a row and a
 * column behind it, and 0x14 one byte more. '^', '+' and a set bit 7 end a text. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "view/inside.h"

#define WIDE     160                    /* the picture in the frame */
#define HIGH     96
#define FRAME_X  80
#define FRAME_Y  40
#define LINE_X   80                     /* the text that goes by */
#define LINE_Y   152
#define LINE_W   160

/* Colours of the set "title": 8 from the top row of a letter down. */
#define C_WARM   0xD0
#define C_COLD   0xD8
#define C_LINE   0xE8
#define C_PAGE   0xF0
#define C_FRAME  0xF7                   /* nothing in the frame */
#define C_SHADE  0x61                   /* the ground of the line */

/* The original's texts and tables. */
#define T_START     0x7C59              /* lines: '(' starts one, ')' goes back to it */
#define T_STICK     0x7CA8
#define T_KEYS      0x7CBF
#define T_NAME      0x7CD7
#define T_NEXT      0x7D04
#define T_NEXT2     0x7D1E              /* a '(' in it, or a space from level 4 on */
#define T_NEXT_NO   0x7D33
#define T_PRACTICE  0x7D3C
#define T_YOURS     0x7CE7              /* the place of the score in T_NAME, and of a '-' */
#define T_YOURS_END 0x7CF1
#define P_STICK     0x7FAB              /* pages */
#define P_PRACTICE  0x801D
#define P_KEYS      0x80EB
#define P_SAVED     0x81DE
#define P_FREE      0x824E
#define P_MAD       0x8214
#define P_SCORE     0x825B
#define P_LEVEL     0x784B
#define NAMES       0x7B98
#define TABLE       0x7BB2              /* 10 times a name of 4 letters and a score of 5 bytes */
#define KEY_PLACES  0x7C13
#define KEY_LETTERS 0x7C29
#define KEY_NAMES   0x7C51

/* ---- the original's bytes ---- */

static void orig_set(uint16_t a, uint8_t v)
{
    a -= 0x6000;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(a >> 13));
    *SP_PTR(WIN3 + (a & 0x1FFF)) = v;
}


static void glyph_get(uint8_t c)
{
    ZXN_WRITE_MMU3(PAGE_FONT);
    memcpy(glyph, SP_PTR(WIN3) + ((uint16_t)(uint8_t)(c - 0x20) << 3), 8);
}

/* ---- the picture in the frame: PAGE_FRAMED, columns of 128 bytes ---- */

static uint8_t *framed_at(uint8_t x)
{
    ZXN_WRITE_MMU1(PAGE_FRAMED + (x >> 6));
    return SP_PTR(WIN1 + ((uint16_t)(x & 63) << 7));
}

/* A ground that gets lighter to the bottom. */
static void framed_clear(void)
{
    uint8_t x, y, *q;

    for (x = 0; x != WIDE; ++x) {
        q = framed_at(x);
        for (y = 0; y != HIGH; ++y)
            *q++ = C_PAGE + (y >> 4);
    }
}

static void framed_piece(uint8_t picture, uint8_t y)
{
    static pic_t pic;
    uint8_t x;

    pic_get(picture, &pic);
    put_step = (uint8_t)pic.w;
    put_rows = (uint8_t)pic.h;
    for (x = 0; x != WIDE; ++x) {
        put_to = framed_at(x) + y;
        ZXN_WRITE_MMU3(pic.page);
        put_from = SP_PTR(WIN3 + pic.off) + x;
        column_put();
    }
}

static uint8_t ink;                     /* C_WARM or C_COLD */
static uint8_t text_row, text_col;

static void letter(uint8_t c)
{
    uint8_t x, y, bit, *q;

    if (text_col >= 20 || text_row >= 12 || c < 0x20)
        return;
    glyph_get(c);
    for (x = 0, bit = 0x80; x != 8; ++x, bit >>= 1) {
        q = framed_at((text_col << 3) + x) + (text_row << 3);
        for (y = 0; y != 8; ++y, ++q)
            *q = glyph[y] & bit ? ink + y : C_PAGE + (text_row >> 1);
    }
    ++text_col;
}

/* A text of the original, to its end. Gives the address after it. */
static uint16_t say(uint16_t a)
{
    uint8_t c, v;

    for (;;) {
        v = orig8(a++);
        c = v & 0x7F;
        if (c == '^' || c == '+')
            return a;
        if (c == 0x16) {
            text_row = orig8(a++);
            text_col = orig8(a++);
            continue;
        }
        if (c == 0x14) {
            ++a;
            continue;
        }
        letter(c);
        if (v & 0x80)
            return a;
    }
}

/* The digits of a score: spaces for its first zeros. */
static void digits_make(const uint8_t *score)
{
    uint8_t n, v, zero = 1;

    for (n = 0; n != 10; ++n) {
        v = score[n >> 1];
        v = n & 1 ? v & 15 : v >> 4;
        if (v || n == 9)
            zero = 0;
        digits[n] = zero ? ' ' : '0' + v;
    }
}

static void number(uint8_t n)
{
    digits[2] = '0' + n % 10;
    digits[1] = n > 9 ? '0' + n / 10 % 10 : ' ';
    digits[0] = n > 99 ? '0' + n / 100 : ' ';
}

/* ---- Layer 2 ---- */

static uint8_t *screen_at(uint16_t x)
{
    ZXN_WRITE_MMU0(PAGE_LAYER2 + (uint8_t)(x >> 5));
    return SP_PTR((uint16_t)((uint8_t)x & 31) << 8);
}

/* n characters of the picture at its top and at its bottom, with nothing outside. */
static void frame_show(uint8_t n)
{
    uint8_t x, part = n << 3, gap = 48 - part;
    uint8_t *q;
    const uint8_t *p;

    for (x = 0; x != WIDE; ++x) {
        p = framed_at(x);
        q = screen_at((uint16_t)x + FRAME_X) + FRAME_Y;
        if (gap) {
            sp_dma_fill(q, gap, C_FRAME);
            sp_dma_fill(q + 96 - gap, gap, C_FRAME);
        }
        if (part) {
            sp_dma_copy(p, q + gap, part);
            sp_dma_copy(p + 96 - part, q + 48, part);
        }
    }
}

static void screen_piece(uint8_t picture, uint16_t x, uint8_t y)
{
    static pic_t pic;
    uint8_t k;

    pic_get(picture, &pic);
    put_step = (uint8_t)pic.w;
    put_rows = (uint8_t)pic.h;
    for (k = 0; k != (uint8_t)pic.w; ++k) {
        put_to = screen_at(x + k) + y;
        ZXN_WRITE_MMU3(pic.page);
        put_from = SP_PTR(WIN3 + pic.off) + k;
        column_put();
    }
}

static void screen_letter(uint8_t c, uint16_t x, uint8_t y)
{
    uint8_t k, r, bit, *q;

    glyph_get(c);
    for (k = 8, bit = 0x80; k; --k, bit >>= 1, ++x) {
        q = screen_at(x) + y;
        for (r = 0; r != 8; ++r, ++q)
            if (glyph[r] & bit)
                *q = C_COLD + r;
    }
}

/* ---- the text that goes by ---- */

static uint8_t bits_at;                 /* the first column */
static uint16_t line_text;
static uint8_t letter_left;

static void line_start(uint16_t text)
{
    memset(bits, 0, LINE_W);
    bits_at = 0;
    letter_left = 0;
    line_text = text;
}

static void line_step(void)
{
    uint8_t x, k, c, v, y, *q;

    if (!letter_left) {
        for (;;) {
            c = orig8(line_text++);
            if (c == ')') {
                do
                    --line_text;
                while (orig8(line_text) != '(');
            } else if (c != '(' && c != '$')
                break;
        }
        glyph_get(c);
        for (k = 0; k != 8; ++k) {
            v = 0;
            for (y = 0; y != 8; ++y)
                v = v << 1 | (glyph[y] >> (7 - k) & 1);
            letter_bits[k] = v;
        }
        letter_left = 8;
    }
    bits[bits_at] = letter_bits[8 - letter_left];
    --letter_left;
    if (++bits_at == LINE_W)
        bits_at = 0;
    k = bits_at;
    for (x = 0; x != LINE_W; ++x) {
        q = screen_at((uint16_t)x + LINE_X) + LINE_Y;
        v = bits[k];
        for (y = C_LINE; y != C_LINE + 8; ++y, v <<= 1)
            *q++ = v & 0x80 ? y : C_SHADE;
        if (++k == LINE_W)
            k = 0;
    }
}

/* A frame: the line goes on by a pixel, 50 times in a second. */
static uint8_t sixth;
static void frame(void)
{
    tick_wait();
    if (steps == 6 && ++sixth == 6) {
        sixth = 0;
        tick_wait();
    }
    line_step();
    sound_frame();
}

static void page_open(void)
{
    uint8_t n;

    for (n = 0; n != 7; ++n) {
        frame();
        frame_show(n);
    }
}

static void page_close(void)
{
    uint8_t n = 7;

    do {
        --n;
        frame();
        frame_show(n);
    } while (n);
}

static void hands_off(void)
{
    while (row_read(0) || (control && controls_read()))
        frame();
    letter_read();
}

/* The key that starts: fire, or ENTER when the keyboard has the control. */
static uint8_t starts(void)
{
    return control ? controls_read() & KEY_FIRE : row_read(0xBF) & 1;
}

/* ---- the pages ---- */

static void gang_page(void)
{
    uint8_t x, y, *q;

    for (x = 0; x != WIDE; ++x) {
        q = framed_at(x);
        for (y = 0; y != HIGH; ++y)
            *q++ = y > 74 ? 0x91 + (y > 84) : 0x52 + (y >> 3);
    }
    framed_piece(PIC_TITLE_GANG_TOP, 0);
    framed_piece(PIC_TITLE_GANG_LOW, 48);
}

static void stick_page(void)
{
    uint8_t c, n;

    page_close();
    framed_clear();
    ink = C_COLD;
    say(P_STICK);
    line_start(T_STICK);
    page_open();
    for (;;) {
        frame();
        c = letter_read();
        n = c == 'K' ? 1 : c == 'I' ? 2 : c == 'C' ? 3 : 0;
        if (n)
            break;
    }
    control = n;
}

static void practice_page(void)
{
    uint8_t c;

    page_close();
    framed_clear();
    ink = C_COLD;
    say(P_PRACTICE);
    line_start(T_PRACTICE);
    page_open();
    do {
        frame();
        c = letter_read();
    } while (c < '1' || c > '5');
    g.practice = c == '5' ? 0 : c - '0';
    g.level = g.practice;
}

static void keys_page(void)
{
    uint8_t n, k, row, bit = 0, high = 0, v;
    uint16_t place = KEY_PLACES;

    page_close();
    framed_clear();
    ink = C_COLD;
    say(P_KEYS);
    line_start(T_KEYS);
    page_open();
    ink = C_WARM;
    for (n = 0; n != 5; ++n) {
        hands_off();
        for (row = 0xFF; row == 0xFF; ) {
            frame();
            for (k = 0, high = 0xFE; k != 8; ++k, high = high << 1 | 1) {
                v = row_read(high);
                for (bit = 0; bit != n; ++bit)      /* no key twice */
                    if (new_rows[bit] == high)
                        v &= ~new_keys[bit];
                if (v) {
                    for (bit = 0; !(v & 1); ++bit)
                        v >>= 1;
                    row = k;
                    break;
                }
            }
        }
        new_rows[n] = high;
        new_keys[n] = 1 << bit;
        place = say(place);
        v = orig8(KEY_LETTERS + row * 5 + bit);
        if (v < 0x20) {
            letter(orig8(KEY_NAMES + v));
            v = orig8(KEY_NAMES + 1 + v);
        }
        letter(v);
        frame_show(6);
    }
    hands_off();
    memcpy(key_rows, new_rows, 5);
    memcpy(key_bits, new_keys, 5);
    control = 0;
}

static void table_row(uint8_t n, uint8_t colour)
{
    uint16_t a = TABLE + (uint16_t)n * 9;
    uint8_t k;

    ink = colour;
    text_row = n + 1;
    text_col = 1;
    letter(n == 9 ? '1' : ' ');
    letter(n == 9 ? '0' : '1' + n);
    letter(' ');
    letter(' ');
    for (k = 0; k != 4; ++k)
        letter(orig8(a + k));
    for (k = 0; k != 5; ++k)
        line[k] = orig8(a + 4 + k);
    digits_make(line);
    for (k = 0; k != 10; ++k)
        letter(digits[k]);
}

/* The high scores, and the name of a new one. */
static void scores_page(void)
{
    uint8_t n, k, c, v, at = 10, left = 0, turn = 0;
    uint16_t a, wait;

    for (n = 0; n != 10 && at == 10; ++n) {
        a = TABLE + 4 + (uint16_t)n * 9;
        for (k = 0; k != 5; ++k) {
            v = orig8(a + k);
            if (v != g.score[k]) {
                if (v < g.score[k])
                    at = n;
                break;
            }
        }
    }
    digits_make(g.score);
    for (k = 0; k != 10; ++k)
        orig_set(T_YOURS + k, digits[k] == ' ' ? '$' : digits[k]);
    orig_set(T_YOURS_END, at == 10 ? ')' : ' ');
    if (at != 10) {
        for (a = TABLE + 89; a >= TABLE + 9 + (uint16_t)at * 9; --a)
            orig_set(a, orig8(a - 9));
        a = TABLE + (uint16_t)at * 9;
        for (k = 0; k != 4; ++k)
            orig_set(a + k, '.');
        for (k = 0; k != 5; ++k)
            orig_set(a + 4 + k, g.score[k]);
        left = 4;
    }
    framed_clear();
    for (n = 0; n != 10; ++n)
        table_row(n, n == at ? C_WARM : C_COLD);
    line_start(T_NAME);
    page_open();
    for (n = 50; n; --n)
        frame();
    hands_off();
    for (wait = 750; wait; --wait) {
        frame();
        if (starts())
            break;
        c = letter_read();
        if (!left)
            continue;
        wait = 750;
        if (c == 13)
            break;
        if ((c >= 'A' && c <= 'Z') || c == ' ')
            orig_set(TABLE + (uint16_t)at * 9 + 4 - left--, c);
        if (!(++turn & 7) || c) {
            table_row(at, turn & 8 ? C_WARM : C_LINE);
            frame_show(6);
        }
    }
    if (at != 10)
        table_row(at, C_WARM);
    page_close();
}

/* A scientist is free. */
static void saved_page(void)
{
    uint8_t n;
    uint16_t a, wait;

    framed_clear();
    ink = C_WARM;
    say(P_SAVED);
    ink = C_COLD;
    orig_set(T_NEXT2, g.level < 4 ? '(' : ' ');
    if (g.level < 5) {
        for (a = NAMES, n = g.level; n; --n)
            while (orig8(a++) != '^')
                ;
        letter(' ');
        letter(' ');
        say(a);
        say(P_FREE);
    } else {
        number(g.level - 4);
        for (n = 0; n != 3; ++n)
            letter(digits[n]);
        say(P_MAD);
        if (g.level != 5)
            letter('S');
    }
    say(P_SCORE);
    digits_make(g.score);
    ink = C_WARM;
    for (n = 0; n != 10; ++n)
        letter(digits[n]);
    if (!++g.level)
        ++g.level;
    number(g.level);
    for (n = 0; n != 3; ++n)
        orig_set(T_NEXT_NO + n, digits[n] == ' ' ? '$' : digits[n]);
    /* its ')' goes back to the last '(' */
    line_start(g.level > 4 ? T_NEXT : T_NEXT2);
    page_open();
    hands_off();
    for (wait = 512; wait && !starts(); --wait)
        frame();
    page_close();
}

static void screen_make(void)
{
    uint8_t n;
    uint16_t x;

    ZXN_WRITE_REG(NR_DISPLAY, 0);
    ZXN_WRITE_REG(NR_TILEMAP, 0);
    for (n = 0; n != 10; ++n) {
        ZXN_WRITE_MMU0(PAGE_LAYER2 + n);
        ZXN_WRITE_MMU1(PAGE_OWN + 1 + n);
        sp_dma_copy(SP_PTR(WIN1), SP_PTR(WIN0), 0x2000);
    }
    screen_piece(PIC_TITLE_STATUE, 32, 32);
    screen_piece(PIC_TITLE_STATUE, 256, 32);
    screen_piece(PIC_TITLE_MAKER, 34, 176);
    screen_piece(PIC_TITLE_LOGO, 88, 168);
    screen_piece(PIC_TITLE_FACE, 246, 168);
    if (g.practice) {
        for (n = 0, x = 32; n != 6; ++n, x += 8)
            screen_letter(orig8(P_LEVEL + n), x, 224);
        screen_letter('0' + g.practice, x, 224);
        screen_letter('P', x + 16, 224);
        screen_letter('M', x + 24, 224);
    }
    /* the colours of the title, with 9 bits each */
    ZXN_WRITE_MMU3(PAGE_FONT);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (x = 0; x != 512; ++x)
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, *SP_PTR(WIN3 + P_TITLE + x));
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 159);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_WRITE_REG(NR_LAYER2_X8, 0);
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, 0);
    line_start(T_START);
    frame_show(0);
    tick_wait();
    ZXN_WRITE_REG(NR_DISPLAY, 0x80);
}

static void screen_end(void)
{
    ZXN_WRITE_REG(NR_DISPLAY, 0);
    ZXN_WRITE_REG(NR_TILEMAP, 0x81);
}

/* menu_seen: no game was there yet, so there is no score to show. */
static uint8_t menu_seen;

void *menu_run(void)
{
    uint8_t c, seen = menu_seen;

    screen_make();
    menu_seen = 1;
    if (g.mode == MODE_SAVED && !g.practice) {
        saved_page();
        screen_end();
        return 0;
    }
    g.mode = MODE_OVER;
    if (seen && !g.practice)
        scores_page();
    for (;;) {
        gang_page();
        line_start(T_START);
        page_open();
        hands_off();
        for (;;) {
            frame();
            if (starts()) {
                page_close();
                screen_end();
                return 0;
            }
            c = letter_read();
            if (c == 13 || c == 'J' || c == 'K' || c == 'P')
                break;
        }
        if (c == 13) {
            page_close();
            screen_end();
            return 0;
        }
        if (c == 'J')
            stick_page();
        else if (c == 'K')
            keys_page();
        else
            practice_page();
        page_close();
        if (c == 'P')
            screen_make();
    }
}
