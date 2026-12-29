/* Main memory: the interrupt, the sound, the keys. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "copper/copper.h"
#include "input/input.h"
#include "game/game.h"

volatile uint8_t ticks;
uint8_t steps;
orig_read_t request;

static uint8_t vectors[64];

uint8_t orig8(uint16_t a)
{
    a -= 0x6000;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(a >> 13));
    return *SP_PTR(WIN3 + (a & 0x1FFF));
}

/* R changes with every instruction. */
static uint8_t refresh(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}
/* C has no way to read R. */

uint8_t rules_random(uint8_t mask) { return (refresh() ^ (ticks << 2)) & mask; }

/* ---- keys ---- */

uint8_t control;
uint8_t key_rows[5] = { 0xFE, 0xFE, 0xDF, 0xBF, 0xDF };
uint8_t key_bits[5] = { 0x02, 0x04, 0x02, 0x04, 0x01 };
static const uint8_t key_does[5] = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_FIRE };
static const uint8_t stick2_does[5] = { KEY_FIRE, KEY_UP, KEY_DOWN, KEY_RIGHT, KEY_LEFT };
static const uint8_t cursor_does[5] = { KEY_FIRE, 0, KEY_RIGHT, KEY_UP, KEY_DOWN };

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

static uint8_t bits_to(uint8_t k, const uint8_t *does)
{
    uint8_t v = 0;

    for (; k; k >>= 1, ++does)
        if (k & 1)
            v |= *does;
    return v;
}

uint8_t controls_read(void)
{
    uint8_t n, v = 0;

    switch (control) {
    case 1:
        return sp_joy1_read() & 0x1F;
    case 2:
        return bits_to(row_read(0xEF), stick2_does);
    case 3:
        v = bits_to(row_read(0xEF), cursor_does);
        return row_read(0xF7) & 0x10 ? v | KEY_LEFT : v;
    }
    for (n = 0; n != 5; ++n)
        if (row_read(key_rows[n]) & key_bits[n])
            v |= key_does[n];
    return v;
}

void keys_up(void)
{
    while (row_read(0)) {
        tick_wait();
        sound_frame();
    }
}

/* The original's table: a letter for each key, from the row of CAPS SHIFT on. 2 is
 * ENTER, 4 is SPACE, 0 and 6 are the shifts. */
#define KEY_LETTERS 0x7C29

uint8_t letter_read(void)
{
    static uint8_t last;
    uint8_t high = 0xFE, n, k, c, found = 0;
    uint16_t at = KEY_LETTERS, p;

    for (n = 8; n; --n, high = high << 1 | 1, at += 5)
        for (k = row_read(high), p = at; k; k >>= 1, ++p)
            if (k & 1) {
                c = orig8(p);
                if (c == 2)
                    c = 13;
                else if (c == 4)
                    c = ' ';
                if (c > 6)
                    found = c;
            }
    if (found == last)
        return 0;
    last = found;
    return found;
}

void text_tiles(uint8_t row, uint8_t col, const char *s, uint8_t attr)
{
    uint8_t *p = TILE_AT(row, col);

    for (; *s; ++s) {
        *p++ = *s;
        *p++ = attr;
    }
}

/* ---- sound ----
 *
 * The original plays one note of a sound in each interrupt, with the beeper
 * routine of the ROM. Here the same times of the speaker add up to a level for
 * each video line, and the copper writes one to the DAC at each line. wave is a
 * ring: the program writes at wave_in, the interrupt reads at wave_out.
 */
#define LINE_T     224          /* T-states of the original in a line */
#define LINES      312          /* of the copper's list, and in an interrupt of the original */
#define LOW        0x40
#define WAVE       1024
#define SOUNDS     0x9496       /* 4 bytes for each: the periods, cycles - 1, notes */

uint8_t wave[WAVE];
static volatile uint16_t wave_in, wave_out;
static uint8_t line_left = LINE_T, line_on, speaker;
static uint16_t frame_lines;
static uint8_t quiet;
static uint8_t still = LOW;     /* what the DAC keeps after the last sample */
uint8_t asked;
static uint8_t notes, cycles;
static uint16_t periods;

#define pending() ((uint16_t)(wave_in - wave_out) & (WAVE - 1))

static void line_put(void)
{
    wave[wave_in] = LOW + (line_on >> 1);
    wave_in = (wave_in + 1) & (WAVE - 1);
    line_left = LINE_T;
    line_on = 0;
}

/* The speaker stays as it is for t T-states. */
static void hold(uint16_t t)
{
    while (t >= line_left) {
        if (speaker)
            line_on += line_left;
        t -= line_left;
        line_put();
    }
    line_left -= (uint8_t)t;
    if (speaker)
        line_on += (uint8_t)t;
}

void sound_stop(void)
{
    notes = 0;
    asked = 0;
}

void sound_ask(uint8_t n)
{
    if (n)
        asked = n;
}

void sound_frame(void)
{
    uint16_t half, end, at;
    uint8_t n;

    if (asked & 0x80 || (asked && !notes)) {
        at = SOUNDS + (((uint16_t)(asked & 0x7F) - 1) << 2);
        periods = (uint16_t)orig8(at + 1) << 8 | orig8(at);
        cycles = orig8(at + 2) + 1;
        notes = orig8(at + 3);
        asked = 0;
    }
    if (!notes || pending() > LINES + 64)
        return;
    half = ((uint16_t)orig8(periods + 1) << 8 | orig8(periods)) * 4 + 120;
    periods += 2;
    --notes;
    end = (wave_in + LINES) & (WAVE - 1);
    for (n = cycles << 1; n; --n) {
        speaker ^= 1;
        hold(half);
    }
    speaker = 0;
    while (wave_in != end)
        line_put();
}

/* Writes n samples from `from` to the copper's list, from the low byte of the
 * address in its memory. A sample is the low byte of a MOVE, 4 bytes from the
 * next one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. */
static void wave_frame(void)
{
    uint16_t have = pending(), todo = frame_lines, line, n;

    if (!have) {
        if (quiet)
            return;
        quiet = 1;
    } else
        quiet = 0;
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (have) {
            if (n > have)
                n = have;
            if (n > WAVE - wave_out)
                n = WAVE - wave_out;
            send_still = 0;
            send_from = wave + wave_out;
            still = wave[wave_out + n - 1];
            wave_out = (wave_out + n) & (WAVE - 1);
            have -= n;
        } else {
            send_still = 1;
            send_from = &still;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
}

/* ---- the frame interrupt ---- */

static void frame(void)
{
    wave_frame();
    ++ticks;
}

void tick_wait(void)
{
    uint8_t t = ticks;

    while (t == ticks)
        intrinsic_halt();
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sys_start(void)
{
    uint16_t n;
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));
    uint8_t hz60 = sp_video_is_60hz();

    steps = hz60 ? 6 : 5;
    frame_lines = hz60 ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, LOW);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
    sp_irq_im2_on(table, frame);
}
