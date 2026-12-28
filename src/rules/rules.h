/* The rules of the game. They change the state here and never the screen. This folder
 * has no hardware in it: test/rules builds it for the computer too. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the field: 24 rows of 32 cells -----------------------------------------
 *
 * A shot stops at each cell that does not have the colours SHOT_PASSES, also at an
 * empty one. So the colours of a cell are part of the rules. */
#define ROWS          24
#define COLS          32
#define SHOT_PASSES   5             /* cyan on black */

extern uint8_t cell[ROWS * COLS];   /* what is in it */
extern uint8_t attr[ROWS * COLS];   /* its colours, as the Spectrum has them */

#define CELL_EMPTY    0
#define CELL_LETTER   0             /* + code - 32: a letter of the ROM's font */
#define CELL_MAN      128           /* + code - 32: a part of a man */
#define CELL_BLOCK    176           /* + code - 128: a character of four blocks */
#define CELL_UDG      192           /* + 0 to 20: scenery, guns, shots */
#define UDG_TUFT      (CELL_UDG + 7)
#define UDG_GUN_TWO   (CELL_UDG + 8)
#define UDG_GUN_ONE   (CELL_UDG + 9)
#define UDG_SHOT_TWO  (CELL_UDG + 10)
#define UDG_FLASH_TWO (CELL_UDG + 11)
#define UDG_FLASH     (CELL_UDG + 12)
#define UDG_SHOT_ONE  (CELL_UDG + 13)

/* --- the players ------------------------------------------------------------*/

enum { POSE_UP, POSE_DOWN, POSE_GUN };

typedef struct {
    uint8_t row;                    /* of his hat, 5 to 16 */
    uint8_t pose;
    uint16_t score;
} man_t;

extern man_t man[2];
extern uint8_t level;               /* 1 to 8 */
extern uint8_t shot_row, shot_col;  /* the shot that flies */
extern uint8_t shot_by;             /* 0, 1; NO_SHOT */
#define NO_SHOT       255

/* What one player presses. */
#define KEY_UP        1
#define KEY_DOWN      2
#define KEY_GUN       4
#define KEY_FIRE      8

/* --- one step after the other -----------------------------------------------
 *
 * The players take turns. A turn is one step, or more when the player shoots, and
 * nobody else moves then. */
typedef struct {
    uint8_t what;                   /* STEP_* */
    uint8_t who;                    /* 0, 1 */
    uint16_t time;                  /* in 1/256 of 1/50 second */
} step_t;

enum {
    STEP_STAY,                      /* the turn is over: nothing */
    STEP_WALK,                      /* the turn is over: man[who] is at a new row */
    STEP_GUN,                       /* the turn is over: man[who] has his gun out */
    STEP_FIRE,                      /* a shot leaves the gun, with a sound */
    STEP_FLY,                       /* the shot is one cell on */
    STEP_GONE,                      /* it left the field */
    STEP_STOP,                      /* it met something, with a sound */
    STEP_HIT                        /* it met the other man, with two sounds. The level is over */
};
extern step_t step;

void game_new(void);
extern uint8_t start_level;         /* the first level less 1: for tests */
/* The next level: its scenery, and both men in their places. Returns 0 after the last. */
uint8_t level_new(void);
extern uint8_t turn_of;             /* whose keys rules_step takes */
extern uint8_t turn_starts;         /* the next step is the first of a turn */
void rules_step(uint8_t keys);

/* --- random numbers: the ROM's sequence -------------------------------------*/

extern uint16_t seed;
uint16_t rnd(void);                 /* RND * 65536 */
/* The original starts the sequence with the number of a sound routine's address, so
 * each level is the same in every game. */
#define SEED_START    94
#define SEED_HIT      250
#define SEED_NAME     144
#define SEED_SHOT     200
#define SEED_LEVEL    44

/* --- texts and scenery of the original: scene.c -----------------------------*/

/* The commands that draw a level, from the BASIC line 7000 + 50 * level on. */
void scene_make(uint8_t n);
extern uint8_t scene_border;
/* The characters of the first PRINT of one line, in an empty field. */
void scene_line(uint16_t line);
/* The PRINT of a line that shows a man, at the row that he has in man. */
void man_print(uint16_t line);
#define LINE_MAN(who, pose)  ((who ? 5000 : 3000) + 10 * (pose))
/* The place of the text of a line in the program, or 0. */
uint16_t line_find(uint16_t line);

/* String k of a BASIC line, from 0. text_at has its place and text_len its length.
 * Returns 0 when the line has no such string. */
uint8_t text_find(uint16_t line, uint8_t k);
extern uint16_t text_at;
extern uint8_t text_len;

/* --- sounds of the original: sweep.c ----------------------------------------*/

#define SOUND_SHOT    32200
#define SOUND_HIT     32250
#define SOUND_LEVEL   32300
#define SOUND_START   32350
#define SOUND_NAME    32400

/* The tones of a sound, one after the other: sweep_next returns 0 after the last. */
void sweep_start(uint16_t routine, uint8_t border);
uint8_t sweep_next(void);
extern uint16_t sweep_period;
extern uint8_t sweep_cycles;
#define SWEEP_HALF(period)  ((period) * 4 + 120)    /* T-states of half a cycle */
uint16_t sweep_time(uint16_t routine, uint8_t border);  /* in 1/256 of 1/50 second */

/* --- the platform has these ---*/

uint8_t code8(uint16_t address);    /* a byte of the machine code */
/* A byte of the BASIC program. */
uint8_t basic8(uint16_t at);
extern uint16_t basic_size;

#endif
