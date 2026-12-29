/* The state of the game, in main memory: the rules change it, the view reads it. */
#include "rules.h"

rules_t g;
level_t level;
uint8_t picture_flags[73];
uint16_t floor_map;
