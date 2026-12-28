/* The men, their guns and the shot: hardware sprites, 8 bits for a pixel.
 *
 * The rules move a man by a whole cell in one turn. Here he takes the time of the turn
 * for it, a pixel at a time. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game.h"

#define FIELD_X       32
#define FIELD_Y       32

/* The patterns. A man has five pictures of three: with his gun out, going up, going
 * down, and the last two with the other foot in front. */
#define PATTERN_MEN   0
#define PATTERN_GUNS  30            /* UDG 8 to 13 */
#define PATTERN_PUFF  36            /* 4, small to large */
#define PATTERN_SHADE 40
#define PATTERNS      41

#define SHADE         50            /* the indexes of tools/art/colours.py */
#define SMOKE         44
#define FIRE          39

typedef struct {
    int16_t from, to;               /* the top, in pixels of the field */
    uint16_t past, time;            /* how much of the way he has gone, and all of it */
    uint8_t y;
} walk_t;
BANK_ARRAY(walk_t, walk, 2);
BANK_ARRAY(uint16_t, half_time, 2);  /* how long the last turn of each was */

static uint16_t step_past;          /* the time since the step began */
static uint8_t fall;                /* the man that was hit + 1 */
static uint16_t fall_past;

/* ---- the patterns ---- */

static uint8_t *pattern(uint8_t n)
{
    ZXN_WRITE_MMU3(PAGE_PATTERNS + (n >> 5));
    return SP_PTR(WIN_B | (uint16_t)(n & 31) << 8);
}

static void part_copy(const uint8_t *from, uint8_t n, uint8_t at)
{
    uint8_t *to = pattern(n) + at, k;

    for (k = 0; k != 8; ++k, from += 8, to += 16)
        memcpy(to, from, 8);
}

/* The original's own line puts the man in cell, and says so which characters he has. */
static void man_cut(uint8_t who, uint8_t pose, uint16_t pic, uint8_t first)
{
    const uint8_t *part = cell + COLS + (who ? 30 : 0);
    uint8_t n, k, at;

    man[who].row = 1;                   /* the line clears the row above too */
    sp_far16_ptr((sp_far16_ptr_fn_t)man_print, (void *)LINE_MAN(who, pose), RULES);
    pic_get(pic, &picture_at);
    ZXN_WRITE_MMU2(picture_at.page);
    for (n = 0; n != 5; ++n, part += COLS)
        for (k = 0; k != 2; ++k) {
            at = n << 1 | k;
            part_copy(SP_PTR(WIN_A) + picture_at.off + ((uint16_t)(uint8_t)(part[k] - CELL_MAN) << 6), first + (at >> 2),
                      (at & 1) << 3 | (at & 2) << 6);
        }
}

static const uint8_t puff_room[4] = { 6, 20, 42, 60 };      /* the square of the radius */
BANK_TABLE(uint8_t, puff);

/* A round cloud of smoke. The first two have fire in the middle, and the last two are
 * open there. The shadow is for a man's feet. */
static void puff_make(uint8_t n)
{
    uint8_t x, y, *to = pattern(PATTERN_PUFF + n), dx, dy, d, v, size = puff[n];

    for (y = 0; y != 16; ++y)
        for (x = 0; x != 16; ++x, ++to) {
            dx = x < 8 ? 7 - x : x - 8;
            dy = y < 8 ? 7 - y : y - 8;
            d = dx * dx + dy * dy;
            if (d > size)
                continue;
            v = SMOKE + 2;
            if (y > 8)
                --v;
            if (x > 11)
                --v;
            if (n < 2) {
                if (d < size >> 1)
                    v = d < 4 ? FIRE + 4 : FIRE + 3;
                else if (!n)
                    v = FIRE + 1;
            } else {
                if (d < puff[n - 2])
                    continue;
                if (d < puff[n - 1] && !((x ^ y) & 2))
                    continue;
            }
            *to = v;
        }
}

static void shade_make(void)
{
    uint8_t x, y, *to = pattern(PATTERN_SHADE), dx, dy;

    for (y = 0; y != 8; ++y)
        for (x = 0; x != 16; ++x, ++to) {
            dx = x < 8 ? 7 - x : x - 8;
            dy = y < 4 ? 3 - y : y - 4;
            if ((uint8_t)(dx * dx + dy * dy * 5) < 50)
                *to = SHADE;
        }
}

void *view_start(void)
{
    uint8_t who, n;

    ZXN_WRITE_MMU3(PAGE_PATTERNS);
    memset(SP_PTR(WIN_B), PIC_TRANSPARENT, 0x2000);
    ZXN_WRITE_MMU3(PAGE_PATTERNS + 1);
    memset(SP_PTR(WIN_B), PIC_TRANSPARENT, 0x2000);
    for (who = 0; who != 2; ++who) {
        n = PATTERN_MEN + who * 15;
        man_cut(who, POSE_GUN, who ? PIC_MEN_TWO : PIC_MEN_ONE, n);
        man_cut(who, POSE_UP, who ? PIC_MEN_TWO : PIC_MEN_ONE, n + 3);
        man_cut(who, POSE_DOWN, who ? PIC_MEN_TWO : PIC_MEN_ONE, n + 6);
        man_cut(who, POSE_UP, who ? PIC_MEN_TWO_STEP : PIC_MEN_ONE_STEP, n + 9);
        man_cut(who, POSE_DOWN, who ? PIC_MEN_TWO_STEP : PIC_MEN_ONE_STEP, n + 12);
    }
    pic_get(PIC_MEN_GUNS, &picture_at);
    ZXN_WRITE_MMU2(picture_at.page);
    for (n = 0; n != 6; ++n)
        part_copy(SP_PTR(WIN_A) + picture_at.off + ((uint16_t)n << 6), PATTERN_GUNS + n, 0);
    for (n = 0; n != 4; ++n)
        puff_make(n);
    shade_make();
    ZXN_WRITE_MMU3(PAGE_PATTERNS);
    sp_spr_8bpp_pattern_upload(0, 32, SP_PTR(WIN_B));
    ZXN_WRITE_MMU3(PAGE_PATTERNS + 1);
    sp_spr_8bpp_pattern_upload(32, PATTERNS - 32, SP_PTR(WIN_B));
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 159, 0, 255);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER | RSLS_ENABLE_SPRITES_CLIPING_OVER_BORDER |
                      RSLS_LAYER_PRIORITY_SLU | 0x40);
    view_clear();
    return 0;
}

/* ---- the list of sprites, the top one first ---- */

static uint8_t *next;
static uint8_t used;

static void sprite(uint16_t x, uint8_t y, uint8_t n, uint8_t turn)
{
    if (used == SPRITES)
        return;
    ++used;
    *next++ = (uint8_t)x;
    *next++ = y;
    *next++ = turn | (uint8_t)(x >> 8);
    *next++ = 0xC0 | n;
    *next++ = 0;
}

static void sprites_begin(void)
{
    while (picture_ready)               /* the last one is still to go */
        ;
    next = sprite_bytes;
    used = 0;
}

static void sprites_end(void)
{
    /* A sprite that is off has its five bytes too. */
    for (; used != SPRITES; ++used) {
        next[3] = 0x40;
        next += 5;
    }
    picture_ready = 1;
}

void *view_clear(void)
{
    sprites_begin();
    sprites_end();
    return 0;
}

#define TURNED        0x02
#define UPSIDE_DOWN   0x04
#define MIRRORED      0x08

static void man_add(uint8_t who)
{
    const walk_t *w = walk + who;
    uint8_t n = PATTERN_MEN + who * 15, y = FIELD_Y + w->y, pose = man[who].pose, k;
    uint16_t x = who ? FIELD_X + 240 : FIELD_X;

    if (pose != POSE_GUN) {
        n += pose == POSE_UP ? 3 : 6;
        if (w->past < w->time && w->y & 4)
            n += 6;
    }
    if (fall == who + 1 && fall_past > 1280) {
        /* On his back, with his head away from the other man. */
        y += 25;
        for (k = 0; k != 3; ++k, n = n + 1)
            sprite(who ? x + 24 - (uint8_t)(k << 4) : x - 24 + (uint8_t)(k << 4), y, n, who ? TURNED : TURNED | UPSIDE_DOWN | MIRRORED);
        sprite(who ? x + 8 : x - 16, y + 12, PATTERN_SHADE, 0);
        sprite(who ? x + 20 : x - 4, y + 12, PATTERN_SHADE, 0);
        return;
    }
    if (fall == who + 1) {                  /* thrown back */
        k = (uint8_t)(fall_past >> 8);
        x = who ? x + k : x - k;
        y -= k < 3 ? k : 5 - k;
    } else if (pose == POSE_GUN && cell[((uint16_t)(man[who].row + 2) << 5) | (who ? 29 : 2)] == (who ? UDG_GUN_TWO : UDG_GUN_ONE)) {
        /* The gun of one is the second of the two. A shot that comes past takes it. */
        k = step.what == STEP_FIRE && step.who == who && step_past < 768 ? 2 : 0;
        sprite(who ? x - 8 + k : x + 16 - k, y + 16, who ? PATTERN_GUNS : PATTERN_GUNS + 1, 0);
    }
    for (k = 0; k != 3; ++k, y += 16)
        sprite(x, y, n + k, 0);
    sprite(x, y - 12, PATTERN_SHADE, 0);
}

static void shot_add(void)
{
    uint16_t x = FIELD_X + ((uint16_t)shot_col << 3), t;
    uint8_t y = FIELD_Y + (shot_row << 3), k;

    switch (step.what) {
    case STEP_FIRE:
        k = (uint8_t)(step_past >> 8);
        if (k < 3)
            sprite(x, y, PATTERN_GUNS + (step.who ? 3 : 4), 0);
        if (k < 6)                          /* smoke goes up from the gun */
            sprite(x - 4, y - 6 - k, PATTERN_PUFF + (k >> 1) + (k < 6), 0);
        return;
    case STEP_FLY:
        t = step_past >= step.time ? 8 : (uint8_t)(((uint32_t)step_past << 3) / step.time);
        x = step.who ? x + 8 - t : x - 8 + t;
        sprite(x, y, PATTERN_GUNS + (step.who ? 2 : 5), 0);
        return;
    case STEP_STOP:
    case STEP_HIT:
        k = (uint8_t)(step_past >> 9);
        if (k < 4)
            sprite(x - 4, y - 4 - k, PATTERN_PUFF + k, 0);
    }
}

void *view_make(void *time)
{
    uint8_t n;
    uint16_t t = (uint16_t)time;
    walk_t *w;

    step_past += t;
    if (fall)
        fall_past += t;
    for (n = 0, w = walk; n != 2; ++n, ++w) {
        w->past += t;
        if (w->past >= w->time) {
            w->past = w->time;
            w->y = (uint8_t)w->to;
        } else
            w->y = (uint8_t)(w->from + (int16_t)(((int32_t)(w->to - w->from) * w->past) / w->time));
    }
    sprites_begin();
    shot_add();
    man_add(0);
    man_add(1);
    sprites_end();
    return 0;
}

void *view_step(void)
{
    uint8_t who = step.who;
    walk_t *w = walk + who;

    step_past = 0;
    if (step.what == STEP_WALK) {
        /* He is there when his next turn comes, if the other man does the same as before. */
        w->from = w->y;
        w->to = man[who].row << 3;
        w->past = 0;
        w->time = step.time + half_time[who ^ 1];
    }
    if (step.what <= STEP_GUN)
        half_time[who] = step.time;
    if (step.what == STEP_HIT) {
        fall = (who ^ 1) + 1;
        fall_past = 0;
    }
    draw_step();
    return 0;
}

void *view_level(void)
{
    uint8_t n, k;
    uint16_t score;

    fade_out();
    view_clear();
    draw_scene(level - 1 + SCENE_LEVEL);
    draw_cells();
    if (level != 6 && level != 7)
        draw_border();
    /* The texts are above the field, in the sky. */
    write(1505, 0, FIELD_X, 6, 5);
    for (n = 0; n != 3; ++n) {
        score = n == 0 ? man[0].score : n == 1 ? man[1].score : best_score[0];
        k = number(score, digits);
        if (n != 2)
            write(1505, 1, n ? FIELD_X + 25 * 8 : FIELD_X + 3 * 8, 16, 7);
        write_text(digits, k, FIELD_X + ((uint16_t)(uint8_t)((n == 0 ? 7 : n == 1 ? 29 : 18) - k) << 3), 16, 7);
    }
    for (n = 0; n != 2; ++n) {
        walk[n].from = walk[n].to = man[n].row << 3;
        walk[n].past = walk[n].time = 0;
        half_time[n] = 690;
    }
    fall = 0;
    step.what = STEP_STAY;
    view_make(0);
    fade_in();
    return 0;
}
