/* The title, the end of a game, and the hall of fame. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game.h"

#define VIEW_16       (sp_far16_u8_fn_t)

void *front_start(void)
{
    uint8_t n, k;

    for (n = 0; n != 5; ++n) {
        text_find(20, n);
        memset(best_name[n], ' ', 20);
        for (k = 0; k != text_len; ++k)
            best_name[n][k] = basic8(text_at + k);
        best_score[n] = 1800 - n * 200;
    }
    return 0;
}

static void middle(uint16_t line, uint8_t k, uint8_t y, uint8_t ink)
{
    text_find(line, k);
    write_text(0, text_len, 160 - (uint16_t)text_len * 4, y, ink);
}

void *front_title(void)
{
    uint8_t n, k, y, glow = 0;

    sp_far16(view_clear, VIEW);
    scene_border = 0;
    sp_far16_u8(VIEW_16 draw_scene, SCENE_TITLE, VIEW);
    sp_far16_ptr((sp_far16_ptr_fn_t)scene_line, (void *)1010, RULES);
    sp_far16(draw_logo, VIEW);
    middle(1002, 2, 97, 7);             /* the key that starts a game */
    middle(1002, 0, 176, 6);
    middle(1002, 1, 190, 2);
    for (n = 0, y = 202; n != 5; ++n, y += 10) {
        digits[0] = '1' + n;
        write_text(digits, 1, 56, y, 6);
        write(1003, 1, 64, y, 6);
        write_text(best_name[n], 20, 80, y, 6);
        k = number(best_score[n], digits);
        write_text(digits, k, 280 - ((uint16_t)k << 3), y, 6);
    }
    sp_far16_u8(VIEW_16 draw_glow, 0, VIEW);
    for (n = 1; n != 9; ++n) {
        sp_far16_u8(VIEW_16 draw_fade, n, VIEW);
        sp_far16_u8(VIEW_16 draw_glow, 0, VIEW);
        frames_wait(2);
    }
    do {
        /* 7 colours in 36 frames, as in the original */
        sp_far16_u8(VIEW_16 draw_glow, glow, VIEW);
        glow += 7;
        frames_wait(1);
    } while (key_char() != 'S');
    sound_play(SOUND_START, 0);
    sp_far16(fade_out, VIEW);
    sound_wait();                       /* the rules use sweep_time, which stops a sound */
    return 0;
}

/* Half a cycle, in T-states, of the 12 notes from middle C, and of the C above. */
static const uint16_t half_of_room[13] = { 6689, 6313, 5959, 5625, 5309, 5011, 4730, 4464, 4214, 3977, 3754, 3543, 3344 };
BANK_TABLE(uint16_t, half_of);

/* A BEEP of 1/200 second, RND * 60 semitones above middle C. */
static void beep(void)
{
    uint32_t p = (uint32_t)rnd() * 60;
    uint8_t semi = (uint8_t)(p >> 16), part = (uint8_t)(p >> 8), octave = 0, n;
    uint16_t half;

    for (; semi >= 12; semi -= 12)
        ++octave;
    half = half_of[semi];
    half -= (uint16_t)((uint32_t)(half - half_of[semi + 1]) * part >> 8);
    half >>= octave;
    n = (uint8_t)(17500 / (half << 1));     /* whole cycles in the time */
    sound_tone(half, n ? n * 2 - 1 : 1);
}

/* `before`, a score, `after`. */
static void score_line(uint16_t line, uint8_t first, uint16_t score, uint8_t y, uint8_t ink)
{
    uint8_t k = number(score, digits), n = k;
    uint16_t x;

    text_find(line, first);
    n += text_len;
    text_find(line, first + 1);
    n += text_len;
    x = 160 - (uint16_t)n * 4;
    write(line, first, x, y, ink);
    write_text(digits, k, write_x, y, ink);
    write(line, first + 1, write_x, y, ink);
}

/* A name of 20 characters, one after the other. */
static void name_type(uint8_t place)
{
    uint8_t n, c, held = 0;
    uint16_t x = 80;

    for (n = 0; n != 20; ++n) {
        /* A key that stays down comes again after the time of the original. */
        for (c = 20; ; ) {
            tick_wait();
            if (c)
                --c;
            digits[0] = key_char();
            if (!digits[0])
                held = 0;
            else if (digits[0] != held || !c)
                break;
        }
        held = digits[0];
        best_name[place][n] = held;
        write_text(digits, 1, x, 180, INK_PAPER + 1);
        x += 8;
        sound_play(SOUND_SHOT, 0);
    }
    frames_wait(20);
}

static void name_ask(uint8_t who, uint8_t place)
{
    uint16_t x;

    seed = SEED_NAME;
    sound_play(SOUND_NAME, 0);
    sp_far16(fade_out, VIEW);
    sp_far16_u8(VIEW_16 draw_scene, SCENE_NAME, VIEW);
    text_find(8510, 0);
    x = 160 - (uint16_t)(text_len + 3) * 4;
    write(8510, 0, x, 52, INK_PAPER + 2);
    digits[0] = '1' + who;
    write_text(digits, 1, write_x, 52, INK_PAPER + 2);
    write(8510, 1, write_x, 52, INK_PAPER + 2);
    write(8510, 2, write_x, 52, INK_PAPER + 2);
    middle(8510, 3, 76, INK_PAPER + 4);
    middle(8510, 4, 96, INK_PAPER + 1);
    middle(8510, 5, 116, INK_PAPER + 2);
    middle(8520, 0, 152, INK_PAPER + 4);
    write(8530, 1, 80, 180, INK_PAPER + 1);
    sp_far16(fade_in, VIEW);
    name_type(place);
}

void *front_end(void)
{
    uint8_t n, k, a = man[0].score < man[1].score;

    sp_far16(fade_out, VIEW);
    sp_far16(view_clear, VIEW);
    sp_far16_u8(VIEW_16 draw_scene, SCENE_END, VIEW);
    score_line(8000, 0, man[0].score, 74, 4);
    score_line(8000, 2, man[1].score, 90, 4);
    if (man[0].score == man[1].score)
        middle(8001, 0, 108, 6);
    else
        score_line(a ? 8003 : 8002, 0, a ? man[1].score - man[0].score : man[0].score - man[1].score, 108, 6);
    sp_far16(fade_in, VIEW);
    for (n = 0; n != 200; ++n) {
        beep();
        frames_wait(n % 3 ? 3 : 2);
    }
    for (n = 0; n != 2; ++n)
        for (k = 0; k != 5; ++k)
            if (man[n].score >= best_score[k]) {
                /* The original moves the names down, then stops with an error at the scores:
                 * its line 8525 has a(a) for s(a). Here they go down too. */
                for (a = 4; a != k; --a) {
                    memcpy(best_name[a], best_name[a - 1], 20);
                    best_score[a] = best_score[a - 1];
                }
                best_score[k] = man[n].score;
                name_ask(n, k);
                break;
            }
    sp_far16(fade_out, VIEW);
    return 0;
}
