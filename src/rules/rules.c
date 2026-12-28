/* The game: two men, a turn each, and one shot at a time. The numbers are in
 * docs/map.md. */
#include <stdint.h>
#include <string.h>

#include "bank.h"
#include "rules/rules.h"

/* T-states of the original to 1/256 of its frame of 69888. */
#define T(t)  ((uint16_t)((t) / 273UL))

static const uint16_t time_stay_room[2] = { T(184500), T(188300) };
BANK_TABLE(uint16_t, time_stay);
static const uint16_t time_up_room[2] = { T(440000), T(447000) };
BANK_TABLE(uint16_t, time_up);
static const uint16_t time_down_room[2] = { T(414000), T(419500) };
BANK_TABLE(uint16_t, time_down);
static const uint16_t time_gun_room[2] = { T(262300), T(265500) };
BANK_TABLE(uint16_t, time_gun);
static const uint16_t time_fly_room[2] = { T(104400), T(102100) };
BANK_TABLE(uint16_t, time_fly);
#define TIME_FIRE     T(120000)     /* and the sound */
#define TIME_NO_GUN   T(15300)      /* the wish to shoot with no gun out */
#define TIME_GONE     T(61000)
#define TIME_STOP     T(212000)     /* and the sound */
#define TIME_HIT      T(380000)     /* and two sounds */

enum { AT_START, AT_FLIGHT, AT_WALK };
static uint16_t time_shot, time_hit;    /* the sounds of a shot and of a hit on this level */
static uint8_t at;                  /* the part of the turn that comes next */

static void put(uint8_t row, uint8_t col, uint8_t what, uint8_t colours)
{
    uint16_t n = ((uint16_t)row << 5) | col;

    cell[n] = what;
    attr[n] = colours;
}

/* Shows a man in his pose. The line of the original clears the cells that he leaves too.
 * Those keep the ink of his legs, so they stop a shot: a fault of the original. */
static void man_put(uint8_t who)
{
    man_print(LINE_MAN(who, man[who].pose));
}

void game_new(void)
{
    level = start_level;
    man[0].score = man[1].score = 0;
    seed = level ? SEED_HIT : SEED_START;
}

uint8_t level_new(void)
{
    if (++level == 9)
        return 0;
    man[0].row = 15;
    man[1].row = 6;
    man[0].pose = man[1].pose = POSE_GUN;
    shot_by = NO_SHOT;
    turn_of = 0;
    turn_starts = 1;
    at = AT_START;
    scene_make(level);
    time_shot = sweep_time(SOUND_SHOT, scene_border);
    time_hit = sweep_time(SOUND_HIT, scene_border);
    man_put(0);
    man_put(1);
    seed = SEED_LEVEL;
    return 1;
}

static void turn_over(uint8_t what, uint16_t time)
{
    step.what = what;
    step.time += time;
    turn_of ^= 1;
    turn_starts = 1;
    at = AT_START;
}

static void walk(uint8_t keys)
{
    uint8_t who = turn_of, was = man[who].row, row = was;

    if ((keys & KEY_UP) && was >= 6)
        --row;
    if ((keys & KEY_DOWN) && was < 16)
        ++row;
    if (row == was) {
        turn_over(STEP_STAY, time_stay[who]);
        return;
    }
    man[who].row = row;
    man[who].pose = row < was ? POSE_UP : POSE_DOWN;
    man_put(who);
    turn_over(STEP_WALK, man[who].pose == POSE_UP ? time_up[who] : time_down[who]);
}

/* The shot comes to the next cell. */
static void fly(void)
{
    uint8_t who = turn_of, back, other;
    man_t *m = man + (who ^ 1);

    if (who) {
        back = shot_col--;
        if (!back) {                    /* out at the left */
            put(shot_row, 0, CELL_EMPTY, SHOT_PASSES);
            goto gone;
        }
    } else {
        back = shot_col++;
        if (shot_col == COLS) {
            put(shot_row, COLS - 1, CELL_EMPTY, SHOT_PASSES);
            goto gone;
        }
    }
    put(shot_row, back, CELL_EMPTY, SHOT_PASSES);
    other = attr[((uint16_t)shot_row << 5) | shot_col];
    if (other == SHOT_PASSES) {
        put(shot_row, shot_col, who ? UDG_SHOT_TWO : UDG_SHOT_ONE, SHOT_PASSES);
        step.what = STEP_FLY;
        step.time = time_fly[who];
        return;
    }
    /* What it meets is gone. Player one's shots leave a tuft there. */
    put(shot_row, shot_col, who ? CELL_EMPTY : UDG_TUFT, SHOT_PASSES);
    shot_by = NO_SHOT;
    at = AT_WALK;
    seed = SEED_SHOT;
    step.what = STEP_STOP;
    step.time = TIME_STOP + time_shot;
    if ((who ? shot_col <= 3 : shot_col > 29) && shot_row >= m->row && shot_row < m->row + 5) {
        man[who].score += level * 100;
        seed = SEED_HIT;
        step.what = STEP_HIT;
        step.time = TIME_HIT + time_shot + time_hit;
    }
    return;
gone:
    shot_by = NO_SHOT;
    at = AT_WALK;
    step.what = STEP_GONE;
    step.time = TIME_GONE;
}

void rules_step(uint8_t keys)
{
    man_t *m = man + turn_of;

    step.who = turn_of;
    step.time = 0;
    turn_starts = 0;
    switch (at) {
    case AT_START:
        if (keys & KEY_GUN) {
            m->pose = POSE_GUN;
            man_put(turn_of);
            turn_over(STEP_GUN, time_gun[turn_of]);
            return;
        }
        if (keys & KEY_FIRE) {
            if (m->pose == POSE_GUN) {
                shot_by = turn_of;
                shot_row = m->row + 2;
                shot_col = turn_of ? 28 : 3;
                put(shot_row, shot_col, turn_of ? UDG_FLASH_TWO : UDG_FLASH, SHOT_PASSES);
                at = AT_FLIGHT;
                seed = SEED_SHOT;
                step.what = STEP_FIRE;
                step.time = TIME_FIRE + time_shot;
                return;
            }
            step.time = TIME_NO_GUN;
        }
        walk(keys);
        return;
    case AT_FLIGHT:
        fly();
        return;
    default:
        walk(keys);
    }
}
