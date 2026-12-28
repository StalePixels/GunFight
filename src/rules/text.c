/* Texts of the BASIC program in the player's file. In main memory: every bank uses them. */
#include <stdint.h>

#include "rules/rules.h"

uint16_t text_at;
uint8_t text_len;

/* The place of the text of a line, or 0. */
uint16_t line_find(uint16_t line)
{
    uint16_t a = 0, n;

    while (a < basic_size) {
        n = (uint16_t)basic8(a) << 8 | basic8(a + 1);
        if (n == line)
            return a + 4;
        a += 4 + (basic8(a + 2) | (uint16_t)basic8(a + 3) << 8);
    }
    return 0;
}

uint8_t text_find(uint16_t line, uint8_t k)
{
    uint16_t a = line_find(line);
    uint8_t c;

    if (!a)
        return 0;
    for (;;) {
        c = basic8(a++);
        if (c == 13)
            return 0;
        if (c == 14)
            a += 5;
        if (c != '"')
            continue;
        text_at = a;
        text_len = 0;
        while (basic8(a++) != '"')
            ++text_len;
        if (!k--)
            return 1;
    }
}
