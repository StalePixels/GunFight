/* Start-up, then the game: the order of its scenes, and the time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

/* The time since the step began. A step takes step.time. */
static uint16_t elapsed;
uint16_t frames_shown, frames_gone;     /* for the test of the speed */

static void picture(void)
{
    uint16_t t;

    tick_wait();
    t = time_passed();
    frames_gone += (uint8_t)((t + 64) >> 8);
    ++frames_shown;
    elapsed += t;
    sp_far16_ptr(view_make, (void *)t, VIEW);
}

/* One level, to the shot that ends it. */
static void play(void)
{
    sp_far16(view_level, VIEW);
    sound_play(SOUND_LEVEL, 0);
    time_passed();
    elapsed = 0;
    while (sound_busy())
        picture();
    elapsed = 0;
    do {
        sp_far16_u8((sp_far16_u8_fn_t)rules_step, keys_read(turn_of), RULES);
        sp_far16(view_step, VIEW);
        if (step.what == STEP_FIRE || step.what == STEP_STOP)
            sound_play(SOUND_SHOT, 0);
        else if (step.what == STEP_HIT)
            sound_play(SOUND_SHOT, SOUND_HIT);
        while (elapsed < step.time)
            picture();
        elapsed -= step.time;
    } while (step.what != STEP_HIT);
    elapsed = 0;                        /* he falls, and lies there */
    while (elapsed < 60 << 8)
        picture();
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_TAPE);
    scenes_load();
    sp_far16(draw_start, VIEW);
    sp_far16(view_start, VIEW);
    sp_far16(front_start, FRONT);
    sys_start();
    for (;;) {
        sp_far16(front_title, FRONT);
        sp_far16((sp_far16_fn_t)game_new, RULES);
        while ((uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)level_new, RULES))
            play();
        sp_far16(front_end, FRONT);
    }
}
