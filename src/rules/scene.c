/* Scenery and men from the BASIC program in the player's file.
 *
 * The original has no table of its levels. It draws each one with the items of PRINT:
 * a place, colours and characters, some of them by chance. scene_make reads those
 * items as the description of the level, and puts the characters in cell and attr.
 * man_print does the same for the lines that show a man.
 */
#include <stdint.h>
#include <string.h>

#include "rules/rules.h"

#define T_RND     165
#define T_AT      172
#define T_AND     198
#define T_TO      204
#define T_INK     217
#define T_PAPER   218
#define T_BORDER  231
#define T_FOR     235
#define T_GO_TO   236
#define T_GO_SUB  237
#define T_NEXT    243
#define T_PRINT   245
#define T_CLS     251
#define NUMBER    14                /* five bytes of a number follow */
#define ENTER     13

static uint16_t p;                  /* the reader's place in the program */
static uint8_t row, col;            /* of the next character */
static uint8_t ink, paper;          /* of all that follows */
static uint8_t item_ink, item_paper;/* of the rest of this PRINT */
static uint8_t letters;             /* CELL_LETTER, or CELL_MAN: the font of the men */
static uint8_t count;               /* a, the variable of the loop */

/* --- values, in 1/65536 ---*/

static int32_t value(void)
{
    uint8_t c = basic8(p++);
    uint16_t n;

    if (c == T_RND)
        return rnd();
    if (c == '.' || (c >= '0' && c <= '9')) {
        if (c == '.') {                     /* tenths only */
            n = (uint16_t)((uint32_t)(basic8(p) - '0') * 65536UL / 10);
            p += 7;
            return n;
        }
        while (basic8(p) != NUMBER)
            ++p;
        n = basic8(p + 3) | (uint16_t)basic8(p + 4) << 8;
        p += 6;
        return (int32_t)n << 16;
    }
    /* The original keeps small numbers in variables. */
    switch (c) {
    case 'u': n = 1; break;
    case 'v': n = 2; break;
    case 'r': n = 3; break;
    case 'j': n = 6; break;
    case 'a': n = count; break;
    case 'x': n = man[basic8(p++) - '1'].row; break;    /* x1, x2 */
    default:  n = 0;                        /* t */
    }
    return (int32_t)n << 16;
}

static int32_t product(void)
{
    int32_t n = value();

    while (basic8(p) == '*') {
        ++p;
        n *= (uint8_t)(value() >> 16);
    }
    return n;
}

static int32_t sum(void)
{
    int32_t n = product();

    uint8_t c;

    while ((c = basic8(p)) == '+' || c == '-') {
        ++p;
        if (c == '+')
            n += product();
        else
            n -= product();
    }
    return n;
}

/* The nearest whole number, as the ROM takes it for a place or a colour. */
static uint8_t whole(void) { return (uint8_t)((sum() + 32768) >> 16); }

/* --- PRINT ---*/

#define MEN_BLANK 72                /* the font of the men is blank from here on */

static void character(uint8_t c)
{
    uint16_t n;

    if (col == COLS) {
        col = 0;
        ++row;
    }
    n = ((uint16_t)row << 5) | col++;
    cell[n] = c < 128 ? (letters && c >= MEN_BLANK ? CELL_EMPTY : letters + c - 32) : c < 144 ? CELL_BLOCK + c - 128 : CELL_UDG + c - 144;
    attr[n] = item_paper << 3 | item_ink;
}

static void print(void)
{
    uint16_t from;
    int32_t chance;
    uint8_t n, c;

    item_ink = ink;
    item_paper = paper;
    for (;;) {
        c = basic8(p);
        if (c == ':' || c == ENTER)
            return;
        ++p;
        switch (c) {
        case T_AT:
            row = whole();
            ++p;
            col = whole();
            break;
        case T_INK:
            item_ink = whole();
            break;
        case T_PAPER:
            item_paper = whole();
            break;
        case ',':                           /* spaces, to the middle or the end of the row */
            do
                character(' ');
            while (col & 15);
            break;
        case '"':
            from = p;
            for (n = 0; ; ++n)
                if (basic8(p++) == '"') {
                    if (basic8(p) != '"')
                        break;
                    ++p;                    /* two stand for one in the text */
                }
            if (basic8(p) == T_AND) {       /* AND RND > a number */
                ++p;
                chance = sum();
                ++p;
                if (chance <= sum())
                    from = 0;
            }
            if (from)
                for (; n; --n) {
                    c = basic8(from++);
                    if (c == '"')
                        ++from;
                    character(c);
                }
        }
    }
}

static void line_print(uint16_t line)
{
    p = line_find(line);
    while (basic8(p++) != T_PRINT)
        ;
    print();
}

void scene_line(uint16_t line)
{
    memset(cell, CELL_EMPTY, sizeof cell);
    ink = paper = row = col = 0;
    letters = CELL_LETTER;
    line_print(line);
}

void man_print(uint16_t line)
{
    ink = SHOT_PASSES;
    paper = 0;
    letters = CELL_MAN;
    line_print(line);
}

void scene_make(uint8_t n)
{
    uint16_t again = 0;
    uint8_t last = 0, c;

    letters = CELL_LETTER;
    p = line_find(7000 + 50 * n);
    ink = 5;
    paper = 0;
    memset(cell, CELL_EMPTY, sizeof cell);
    memset(attr, SHOT_PASSES, sizeof attr);
    row = col = 0;
    for (;;) {
        c = basic8(p++);
        switch (c) {
        case T_PRINT:
            print();
            break;
        case T_INK:
            ink = whole();
            break;
        case T_PAPER:
            paper = whole();
            break;
        case T_BORDER:
            scene_border = whole();
            break;
        case T_FOR:                         /* FOR a = first TO last */
            p += 2;
            count = whole();
            ++p;
            last = whole();
            again = p;
            break;
        case T_NEXT:
            ++p;
            if (count++ != last)
                p = again;
            break;
        case T_GO_SUB:                      /* the font: letters have only one here */
            whole();
            break;
        case T_GO_TO:                       /* the end of the scenery */
            return;
        case ENTER:                         /* over the number and the length of the next line */
            p += 4;
        }
    }
}
