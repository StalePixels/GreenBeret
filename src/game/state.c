/* The state that the banks share. */
#include "rules/rules.h"

game_t g;
uint8_t noise[3], slot[2];
uint8_t low[LOW_LEN], wave[256], drop[16], hop[8];
uint8_t shot_steps[12], gun_places[46], levels[6], ladder_ends[8], points[30], foe_first[80], foe_step[4];
uint16_t towers[4];
