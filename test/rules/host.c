/* Our rules on the computer, with the keys and random numbers of a run of the
 * original. host MEMORY LEVEL < LOG: writes the state in the form of original.lua. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

uint8_t memory[65536];
static char line[4096];
static int have, number;

static int next(void)
{
    if (have) return 1;
    if (!fgets(line, sizeof line, stdin)) return 0;
    ++number;
    return have = 1;
}

static int want(char c)
{
    if (next() && (line[0] == 'D' || line[0] == 'O')) { printf("equal to the end, %s", line); exit(0); }
    if (!next() || line[0] != c) {
        printf("line %d: ours wants %c, the original has %.40s\n", number, c, line);
        exit(1);
    }
    have = 0;
    return atoi(line + 2);
}

uint8_t rules_random(uint8_t mask) { (void)mask; return want('V'); }

static void state(char *o)
{
    uint8_t n; int k;
    o += sprintf(o, "P %02x%02x", g.mode, g.lives);
    for (k = 0; k < 5; ++k) o += sprintf(o, "%02x", g.score[k]);
    o += sprintf(o, " %02x %x %x %02x%02x%02x %02x%02x %02x %02x %02x ", g.sound, (uint16_t)g.y, (uint16_t)g.x, g.jump, g.frame, g.facing,
                 g.direction, g.blocked, g.level, g.spawn_wait, g.spawn_side);
    for (k = 0; k < 20; ++k) o += sprintf(o, "%02x", g.taken[k]);
    o += sprintf(o, " F");
    for (n = g.figures, k = 0; n != NONE; n = g.figure[n].next, k = 1)
        o += sprintf(o, "%s%x,%x,%x", k ? ";" : "", g.figure[n].kind, (uint16_t)g.figure[n].y, (uint16_t)g.figure[n].x);
    o += sprintf(o, " G");
    for (n = g.ghosts, k = 0; n != NONE; n = g.ghost[n].next, k = 1) {
        const thing_t *t = g.ghost + n;
        o += sprintf(o, "%s%x,%x,%x,%x,%x,%x,%x,%x", k ? ";" : "", t->kind, (uint16_t)t->y, (uint16_t)t->x, (uint8_t)t->dx, t->script, t->picture, t->mask, t->wait);
    }
}

int main(int argc, char **argv)
{
    static char ours[4096];
    int pass = 0, saved = 0, lost = 0;
    FILE *f = fopen(argv[1], "rb");
    (void)argc;
    if (!f || fread(memory, 1, 65536, f) != 65536) return 2;
    {
        static const uint16_t moves[3][3] = MOVES;
        int k;
        for (k = 0; k < 3; ++k) memcpy(memory + moves[k][0], memory + moves[k][1], moves[k][2]);
    }
    rules_init();
    g.practice = atoi(argv[2]);
    g.mode = MODE_OVER;
    for (;;) {
        if (g.mode == MODE_SAVED) { ++saved; if (!++g.level) ++g.level; }
        if (g.mode == MODE_HIT) ++lost;
        if (g.mode != MODE_HIT) g.keys = want('K');
        if (g.mode >= MODE_SAVED) rules_start(); else rules_pass();
        if (g.mode == MODE_LOST) { g.keys = want('K'); rules_start(); }
        if (g.mode == MODE_OVER) break;
        if (g.mode == MODE_SAVED) { g.sound = 0; continue; }
        state(ours);
        if (!next()) break;
        if (line[0] == 'D' || line[0] == 'O' || line[0] == 'S') break;
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, ours)) {
            printf("pass %d, line %d\n original %s\n ours     %s\n", pass, number, line, ours);
            return 1;
        }
        have = 0;
        ++pass;
        g.sound = 0;
        if (next() && line[0] == 'W') {
            int l, y, x;
            sscanf(line + 2, "%d %d %d", &l, &y, &x);
            g.lives = l; g.y = y; g.x = x; have = 0;
        }
    }
    if (!have) next();
    printf("equal: %d passes, %d lives lost, %d saved, level %d, score %02x%02x%02x, end: %s", pass, lost, saved, g.level, g.score[2], g.score[3], g.score[4], have ? line : "end of the log\n");
    return 0;
}
