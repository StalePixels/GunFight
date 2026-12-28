/* The keyboard, as the original reads it. */
#include <stdint.h>
#include <z80.h>

#include "game.h"

static uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

/* A key counts only when it is the only one of its half row: the original compares the
 * whole port with one number. */
uint8_t keys_read(uint8_t who)
{
    uint8_t k = 0, r;

    if (who) {
        r = row_read(0x7F);             /* SPACE, SYMBOL SHIFT, M, N, B */
        if (row_read(0xDF) == 1)
            k = KEY_UP;                 /* P */
        if (row_read(0xBF) == 1)
            k |= KEY_DOWN;              /* ENTER */
    } else {
        r = row_read(0xFE);             /* CAPS SHIFT, Z, X, C, V */
        if (row_read(0xFB) == 1)
            k = KEY_UP;                 /* Q */
        if (row_read(0xFD) == 1)
            k |= KEY_DOWN;              /* A */
    }
    if (r == 4)
        k |= KEY_GUN;                   /* X, M */
    if (r == 2)
        k |= KEY_FIRE;                  /* Z, SYMBOL SHIFT */
    return k;
}

/* The keys of each half row from bit 0, and with SYMBOL SHIFT. A 0 has no character of
 * its own, or a word of BASIC. */
static const char plain[] = "\0ZXCVASDFGQWERT1234509876POIUY\0LKJH \0MNB";
static const char symbol[] = "\0:`?/~|\\{}\0\0\0<>!@#$%_)('&\";\0][\0=+-^ \0.,*";

uint8_t key_char(void)
{
    uint8_t high = 0xFE, r, n, bit, found = 0, caps = row_read(0xFE) & 1, sym = row_read(0x7F) & 2;

    for (n = 0; n != 40; high = high << 1 | 1) {
        r = row_read(high);
        for (bit = 1; bit != 32; bit <<= 1, ++n) {
            if (!(r & bit) || n == 0 || n == 36)
                continue;
            if (found)
                return 0;               /* two keys */
            found = sym ? symbol[n] : caps && n >= 15 && n < 25 ? 0 : plain[n];
            if (!found)
                return 0;
        }
    }
    return found;
}
