/* The state of the game. In main memory: every bank reads it. */
#include <stdint.h>

#include "rules/rules.h"

uint8_t cell[ROWS * COLS];
uint8_t attr[ROWS * COLS];
man_t man[2];
uint8_t level, start_level;
uint8_t shot_row, shot_col, shot_by;
uint8_t turn_of, turn_starts;
uint8_t scene_border;
step_t step;
uint16_t seed;

uint16_t rnd(void)
{
    uint32_t n = ((uint32_t)seed + 1) * 75 % 65537UL;

    seed = (uint16_t)(n - 1);
    return seed;
}
