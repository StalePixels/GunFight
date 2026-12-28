/* In main memory: the sound reads it at any time.
 *
 * The sounds of the original: each is a row of tones that go down, made by a small
 * routine that calls the ROM's beeper. The routines are the same but for their numbers,
 * and those are read from the player's file.
 *
 * A fault of the original: the step between two tones is not in the routine. It is what
 * the ROM leaves in BC, which is 8 + the colour of the border, and 256 more from the
 * period 256 on. So the sounds are different from level to level. */
#include <stdint.h>

#include "rules/rules.h"

uint16_t sweep_period;
uint8_t sweep_cycles;

static uint16_t next, first, end;
static uint8_t left, gap;

void sweep_start(uint16_t routine, uint8_t border)
{
    left = code8(routine + 1);
    first = next = code8(routine + 4) | (uint16_t)code8(routine + 5) << 8;
    end = code8(routine + 17) | (uint16_t)code8(routine + 18) << 8;
    sweep_cycles = code8(routine + 7) + 1;
    gap = 8 + border;
}

uint8_t sweep_next(void)
{
    if (next >= end) {
        if (!--left)
            return 0;
        next = first;
    }
    sweep_period = next;
    next += gap;
    if (sweep_period & 0x100)
        next += 256;
    return 1;
}

uint16_t sweep_time(uint16_t routine, uint8_t border)
{
    uint32_t t = 0;

    sweep_start(routine, border);
    while (sweep_next())
        t += (uint32_t)SWEEP_HALF(sweep_period) * (uint8_t)(sweep_cycles * 2);
    return (uint16_t)(t / 273);
}
