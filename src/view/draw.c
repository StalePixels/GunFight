/* The picture on Layer 2: scenes, scenery, texts and the fade.
 *
 * Layer 2 has 320 x 256 pixels in columns: pixel x, y is at y of the 256 bytes x. The
 * field of the original starts at 32, 32. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <compress/zx7.h>

#include "layer2/layer2.h"
#include "palette/palette.h"
#include "game.h"

#define FIELD_X       32
#define FIELD_Y       32
#define INKS          128           /* + 8 * ink + shade, in the palette of each scene */
#define PAPERS        136           /* a picture of the field has its paper from here */
#define GLOW          240           /* 8 colours of the logo */
#define SCENES_COUNT  11

BANK_ARRAY(uint8_t, font, 768);     /* the ROM's */
#define TILE_WHEEL    21
#define TILE_PLANK    22
#define TILES         23
BANK_ARRAY(uint8_t, tiles, TILES * 64);
/* What each cell shows: a tile + 1, or 128 + a letter. */
BANK_ARRAY(uint8_t, shown, ROWS * COLS);
BANK_ARRAY(uint8_t, shown_attr, ROWS * COLS);
BANK_ARRAY(uint8_t, bright_l2, 512);    /* the palettes with full light */
BANK_ARRAY(uint8_t, bright_men, 512);

static uint8_t *column(uint8_t page, uint16_t x)
{
    ZXN_WRITE_MMU3(page + (uint8_t)(x >> 5));
    return SP_PTR(WIN_B | (uint16_t)((uint8_t)x & 31) << 8);
}

static void tiles_take(uint16_t pic, uint8_t *to, uint16_t n)
{
    pic_get(pic, &picture_at);
    ZXN_WRITE_MMU3(picture_at.page);
    memcpy(to, SP_PTR(WIN_B) + picture_at.off, n);
}

void *draw_start(void)
{
    memcpy(font, SP_PTR(0x3D00), 768);
    tiles_take(PIC_FIELD_ALL, tiles, TILE_WHEEL * 64);
    tiles_take(PIC_FIELD_WHEEL, tiles + TILE_WHEEL * 64, 64);
    tiles_take(PIC_FIELD_PLANK, tiles + TILE_PLANK * 64, 64);
    ZXN_WRITE_MMU3(11);                 /* a read of the card needs it */
    load_palette(SET_MEN, RPC_SELECT_SPRITES_PALETTE_0);
    sp_pal_9bit_save(RPC_SELECT_SPRITES_PALETTE_0, 0, bright_men, 0);
    draw_fade(0);
    sp_l2_mode_set(SP_L2_MODE_320, 0);
    sp_l2_320_clip_set(0, 319, 0, 255);
    sp_l2_show();
    return 0;
}

/* ---- the light ---- */

static void light(uint8_t palette, const uint8_t *from, uint8_t bright)
{
    uint8_t n = 0, a, r, g, b;

    ZXN_NEXTREGA(REG_PALETTE_CONTROL, palette);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    do {
        a = *from++;
        b = (a & 3) << 1 | *from++;
        if (bright != 8) {
            r = (uint8_t)((a >> 5) * bright) >> 3;
            g = (uint8_t)((a >> 2 & 7) * bright) >> 3;
            b = (uint8_t)(b * bright) >> 3;
            a = r << 5 | g << 2 | b >> 1;
        }
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, a);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b & 1);
    } while (++n);
}

static uint8_t lit;                     /* the light now */

void *draw_fade(uint8_t bright)
{
    lit = bright;
    light(RPC_SELECT_LAYER_2_PALETTE_0, bright_l2, bright);
    light(RPC_SELECT_SPRITES_PALETTE_0, bright_men, bright);
    return 0;
}

void *fade_in(void)
{
    uint8_t n;

    for (n = 1; n != 9; ++n) {
        draw_fade(n);
        frames_wait(2);
    }
    return 0;
}

void *fade_out(void)
{
    uint8_t n;

    for (n = lit; n--; ) {
        draw_fade(n);
        frames_wait(2);
    }
    return 0;
}

/* ---- a scene ---- */

static uint32_t from_at;

/* The next n bytes of the packed scenes. */
static void scenes_read(uint8_t *to, uint16_t n)
{
    uint16_t offset, part;

    while (n) {
        offset = (uint16_t)from_at & 0x1FFF;
        part = 0x2000 - offset;
        if (part > n)
            part = n;
        ZXN_WRITE_MMU3(PAGE_SCENES + (uint8_t)(from_at >> 13));
        memcpy(to, SP_PTR(WIN_B) + offset, part);
        to += part;
        from_at += part;
        n -= part;
    }
}

void *draw_scene(uint8_t n)
{
    static uint16_t lengths[10];
    uint32_t place;
    uint8_t k;

    from_at = SCENES_SIZE - 4 * SCENES_COUNT + 4 * n;
    scenes_read((uint8_t *)&place, 4);
    from_at = SCENES_SIZE + place;
    scenes_read(bright_l2, 512);
    scenes_read((uint8_t *)lengths, sizeof lengths);
    draw_fade(0);
    for (k = 0; k != 10; ++k) {
        scenes_read(stream, lengths[k]);
        ZXN_WRITE_MMU3(PAGE_CLEAN + k);
        dzx7_standard(stream, SP_PTR(WIN_B));
        ZXN_WRITE_MMU2(PAGE_L2 + k);
        memcpy(SP_PTR(WIN_A), SP_PTR(WIN_B), 0x2000);
        sound_fill();
    }
    memset(shown, 0, ROWS * COLS);
    return 0;
}

/* ---- the scenery ---- */

/* What a cell shows. The men, their guns and the shot are sprites. */
static uint8_t look(uint16_t at)
{
    uint8_t c = cell[at], a = attr[at];

    if ((a & 7) == (a >> 3 & 7))        /* the original shows nothing either */
        return 0;
    if (c < 96)
        return c || a > 7 ? 128 + c : 0;
    if (c < CELL_UDG)
        return 0;
    c -= CELL_UDG;
    if (c > 7 && c < 14)
        return 0;
    if (c == 2) {                       /* the brick */
        if (level == 8)
            c = TILE_PLANK;
        else if (at >= COLS && (uint8_t)(cell[at - COLS] - CELL_UDG) < 2)
            c = TILE_WHEEL;
    }
    return c + 1;
}

static void cell_draw(uint8_t what, uint8_t a, uint16_t x, uint8_t y)
{
    const uint8_t *from;
    uint8_t *to, ink = INKS + ((a & 7) << 3), paper = INKS + (a & 0x38) - PAPERS, i, k, v, bits;

    if (what == TILE_WHEEL + 1)
        paper = INKS + 6 * 8 - PAPERS;
    ink -= INKS;
    for (i = 0; i != 8; ++i, ++x) {
        ZXN_WRITE_MMU2(PAGE_CLEAN + (uint8_t)(x >> 5));
        to = column(PAGE_L2, x) + y;
        memcpy(to, to - (WIN_B - WIN_A), 8);
        if (!what)
            continue;
        if (what & 128) {               /* a letter, on a board of its paper */
            from = font + ((uint16_t)(what & 127) << 3);
            bits = 128 >> i;
            for (k = 0; k != 8; ++k)
                *to++ = *from++ & bits ? INKS + ink + 1 : PAPERS + paper + (k == 0 ? 6 : k == 7 ? 3 : 5);
            continue;
        }
        from = tiles + ((uint16_t)(what - 1) << 6) + i;
        for (k = 0; k != 8; ++k, from += 8, ++to) {
            v = *from;
            if (v != PIC_TRANSPARENT)
                *to = v < PAPERS ? v + ink : v + paper;
        }
    }
}

static void check(uint8_t row, uint8_t col)
{
    uint16_t at = ((uint16_t)row << 5) | col;
    uint8_t what = look(at), a = attr[at];

    if (what == shown[at] && (!what || a == shown_attr[at]))
        return;
    shown[at] = what;
    shown_attr[at] = a;
    cell_draw(what, a, FIELD_X + ((uint16_t)col << 3), FIELD_Y + (row << 3));
}

void *draw_cells(void)
{
    uint8_t row, col;

    for (row = 2; row != 22; ++row)
        for (col = 0; col != COLS; ++col)
            check(row, col);
    return 0;
}

/* Only the cells that a step can change: those around the man, or around the shot. */
void *draw_step(void)
{
    uint8_t n, row, col;

    if (step.what == STEP_STAY)
        return 0;
    if (step.what <= STEP_GUN) {
        row = man[step.who].row - 1;
        for (n = 0; n != 7; ++n, ++row)
            for (col = step.who ? 29 : 0; ; ) {
                check(row, col);
                if (++col == 3 || col == COLS)
                    break;
            }
        return 0;
    }
    for (n = 0, col = shot_col - 1; n != 3; ++n, ++col)
        if (col < COLS)
            check(shot_row, col);
    return 0;
}

/* The pattern of a fence comes again after 1, 2 or 3 cells, so also after 6. */
void *draw_border(void)
{
    uint16_t at;
    uint8_t n, k;

    for (k = 4; k <= 21; k += 17)
        for (n = 0; n != 4; ++n) {
            at = (uint16_t)k << 5;
            cell_draw(look(at + 2 + n), attr[at + 2 + n], (uint16_t)n << 3, FIELD_Y + (k << 3));
            at += 26 + n;
            cell_draw(look(at), attr[at], 288 + ((uint16_t)n << 3), FIELD_Y + (k << 3));
        }
    return 0;
}

/* ---- the logo: blocks of 5 x 5 pixels ---- */

#define BLOCK         5

static uint8_t block(uint8_t x, uint8_t y)
{
    uint8_t c;

    if (x >= 64 || y >= 48)
        return 0;
    c = cell[(uint16_t)(y >> 1) << 5 | x >> 1];
    if (c < CELL_BLOCK || c >= CELL_UDG)
        return 0;
    /* bit 0 top right, 1 top left, 2 bottom right, 3 bottom left */
    return c >> (y & 1 ? (x & 1 ? 2 : 3) : (x & 1 ? 0 : 1)) & 1;
}

static void block_draw(uint8_t bx, uint8_t by, uint16_t x, uint8_t y)
{
    uint8_t i, k, v, left = block(bx - 1, by), right = block(bx + 1, by), up = block(bx, by - 1), down = block(bx, by + 1);
    uint8_t *to;

    for (i = 0; i != BLOCK; ++i) {
        to = column(PAGE_L2, x + i) + y;
        for (k = 0; k != BLOCK; ++k) {
            v = 4;
            if (!up && !k || !left && !i)
                v = 7;
            else if (!down && k == BLOCK - 1 || !right && i == BLOCK - 1)
                v = 1;
            else if (!up && k == 1 || !left && i == 1)
                v = 5;
            *to++ = GLOW + v;
        }
        if (!down) {
            *to++ = INKS;
            *to = INKS;
        }
    }
    if (!right)
        for (i = 0; i != 2; ++i)
            memset(column(PAGE_L2, x + BLOCK + i) + y + 1 + i, INKS, BLOCK);
}

/* Each word in the middle, one below the other: the first starts in row 2, and the
 * second in row 8. */
void *draw_logo(void)
{
    uint8_t x, y, first, last, word, top;

    for (word = 0; word != 2; ++word) {
        top = word ? 16 : 4;
        first = 255;
        last = 0;
        for (x = 0; x != 64; ++x)
            for (y = top; y != top + 8; ++y)
                if (block(x, y)) {
                    if (first == 255)
                        first = x;
                    last = x;
                }
        for (x = first; x <= last; ++x)
            for (y = top; y != top + 8; ++y)
                if (block(x, y))
                    block_draw(x, y, 160 - (uint8_t)((uint8_t)(last - first + 1) * BLOCK >> 1) + (uint16_t)(uint8_t)(x - first) * BLOCK,
                               (word ? 52 : 14) + (y - top) * BLOCK);
    }
    return 0;
}

/* The logo goes through the inks 1 to 7, as the original's, and melts from one to the
 * next. */
void *draw_glow(uint8_t at)
{
    uint16_t p = (uint16_t)at * 7;
    uint8_t ink = (uint8_t)(p >> 8), part = (uint8_t)p >> 5, n, i, a[2], c[3];
    const uint8_t *from;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, GLOW);
    for (n = 0; n != 8; ++n) {
        c[0] = c[1] = c[2] = 0;
        for (i = 0; i != 2; ++i) {
            from = bright_l2 + ((INKS + n + (uint16_t)((ink + i) % 7 + 1) * 8) << 1);
            a[0] = i ? part : 8 - part;
            c[0] += (*from >> 5) * a[0];
            c[1] += (*from >> 2 & 7) * a[0];
            c[2] += ((*from & 3) << 1 | from[1]) * a[0];
        }
        c[2] >>= 3;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (c[0] >> 3) << 5 | (c[1] >> 3) << 2 | c[2] >> 1);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, c[2] & 1);
    }
    return 0;
}

/* ---- texts ---- */

static const uint8_t shade_room[8] = { 7, 7, 7, 6, 6, 5, 4, 4 };
BANK_TABLE(uint8_t, shade);

BANK_ARRAY(uint8_t, rows, 8);

/* A letter of the ROM, with thicker lines, light from above and a shadow. What was
 * there before goes. */
static void letter(uint8_t c, uint16_t x, uint8_t y)
{
    const uint8_t *from = font + ((uint16_t)(uint8_t)(c - 32) << 3);
    uint8_t i, k, bits, before, *to;
    uint8_t ink = INKS + ((write_ink & 7) << 3), dark = write_ink & INK_PAPER;

    for (k = 0; k != 8; ++k)
        rows[k] = from[k] | from[k] >> 1;
    if (c == '_') {
        rows[6] = 0;
        rows[7] = 0x7E;
    }
    for (i = 0; i != 8; ++i, ++x) {
        ZXN_WRITE_MMU2(PAGE_CLEAN + (uint8_t)(x >> 5));
        to = column(PAGE_L2, x) + y;
        memcpy(to, to - (WIN_B - WIN_A), 9);
        bits = 128 >> i;
        before = i ? bits << 1 : 0;
        for (k = 0; k != 8; ++k)
            if (rows[k] & bits)
                to[k] = ink + (dark ? 1 + (k >> 2) : shade[k]);
            else if (!dark && k && rows[k - 1] & before)
                to[k] = INKS;
        if (!dark && rows[7] & before)
            to[8] = INKS;
    }
}

void *draw_text(void)
{
    uint8_t n, c;

    for (n = 0; n != write_n; ++n, write_x += 8) {
        c = write_from ? write_from[n] : basic8(text_at + n);
        letter(c, write_x, write_y);
        if (!(n & 7))
            sound_fill();
    }
    return 0;
}
