/* The view's tables, in main memory. */
#include "view/inside.h"

shape_t shapes[0xC3];
cut_t cuts[0x6D];
drawn_t drawn[FIGURES];
seen_t seen[SEEN];
uint8_t order[SEEN];
uint8_t sprites[SEEN * EACH * 5];
uint8_t line[128];
uint8_t score_shown[5];
char text[11];
uint8_t glyph[8];
char digits[11];
uint8_t bits[160];
uint8_t letter_bits[8];
uint8_t new_rows[5], new_keys[5];
