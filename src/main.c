/* Start-up, then the game: the menu, the passes of the rules, and the time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/game.h"

#define VIEW        SP_BANK16(BANK_VIEW)
#define RULES       SP_BANK16(BANK_RULES)
#define MENU        SP_BANK16(BANK_MENU)

/* The rules read the original in MMU3. */
#define RULES_CALL(f)   do { ZXN_WRITE_MMU3(PAGE_ORIG); sp_far16(f, RULES); } while (0)

uint8_t late;                           /* frames that showed no new picture */
uint16_t passes;

/* Keys that the original has beside the controls: Y ends the game, U stops it
 * until U again. */
static uint8_t game_keys(void)
{
    uint8_t k = row_read(0xDF);

    if (k & 0x10)
        return 1;
    if (k & 0x08) {
        keys_up();
        while (!(row_read(0xDF) & 0x08)) {
            tick_wait();
            sound_frame();
        }
        keys_up();
    }
    return 0;
}

/* From the start of a level to the menu. */
static void play(void)
{
    uint8_t step, last, n;

    g.keys = 0;
    RULES_CALL(rules_start);
    sp_far16(view_level, VIEW);
    step = 0;
    last = ticks;
    for (;;) {
        /* the next picture is made here, and shows after the interrupt */
        if (step >= steps) {
            step -= steps;
            if (game_keys()) {
                g.mode = MODE_OVER;
                break;
            }
            g.keys = controls_read();           /* once in a pass, as the original does */
            RULES_CALL(rules_pass);
            ++passes;
            if (g.mode >= MODE_SAVED)
                break;
            if (g.mode == MODE_LOST) {
                g.keys = controls_read();
                RULES_CALL(rules_start);
                sp_far16(view_again, VIEW);
                step = 0;
                last = ticks;
            } else
                sp_far16(view_pass, VIEW);
            sound_ask(g.sound);
            g.sound = 0;
        }
        ++step;
        sp_far16_u8(view_step, step, VIEW);
        sound_frame();
        if (ticks == last)
            tick_wait();
        n = ticks - last;
        last += n;
        sp_far16(view_show, VIEW);
        /* a picture that took too long does not make the game slower */
        if (--n) {
            late += n;
            step += n < steps ? n : steps;
        }
    }
    sound_stop();
    sp_far16(view_hide, VIEW);
}

int main(void)
{
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);          /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (sp_far16(view_load, VIEW)) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);  /* the card failed: a red screen */
        ZXN_NEXTREG(NR_DISPLAY, 0);
        for (;;)
            ;
    }
    RULES_CALL(rules_init);
    sys_start();
    /* the loading screen stays for 4 seconds, or until a key */
    for (n = 0; n != 200 && !row_read(0); ++n)
        tick_wait();
    keys_up();
    sp_far16(view_start, VIEW);
    for (;;) {
        sp_far16(menu_run, MENU);
        play();
    }
}
