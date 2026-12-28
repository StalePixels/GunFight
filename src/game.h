/* What the parts of the program share: the pages, main memory, and the calls into
 * the banks. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "bank.h"
#include "scenes.h"
#include "rules/rules.h"

/* --- pages above 11 ---------------------------------------------------------
 *
 * 18 to 27     Layer 2, 320 x 256
 * 28, 29       SPO/OGE: where the files are on the card
 * 32, 33       bank rules (16)
 * 34, 35       bank view (17)
 * 36, 37       bank front (18)
 * 40 to 42     SPO/OGE: pages boot and disk, and the index of the pictures
 * 48, 49       the tape: an address in it is the offset in the file
 * 50, 51       its finished pictures
 * 52 to 61     the background of the scene, with nothing on it
 * 62, 63       the patterns of the sprites
 * 64 to 71     the packed scenes, data/scenes.bin
 */
#define BANK_RULES    16
#define BANK_VIEW     17
#define BANK_FRONT    18
#define PAGE_L2       18
#define PAGE_TAPE     DATA_TAPE
#define PAGE_CLEAN    52
#define PAGE_PATTERNS 62
#define PAGE_SCENES   64

#define VIEW          SP_BANK16(BANK_VIEW)
#define RULES         SP_BANK16(BANK_RULES)
#define FRONT         SP_BANK16(BANK_FRONT)

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and nothing
 * expects to find it as it was. basic8 and code8 use WIN_B. */
#define WIN_A         0x4000        /* MMU2 */
#define WIN_B         0x6000        /* MMU3 */

/* --- main memory: sys.c ----------------------------------------------------*/

void sys_start(void);
extern volatile uint8_t ticks;      /* frame interrupts */
extern uint8_t hz60;
void tick_wait(void);               /* for the next frame interrupt */
void frames_wait(uint16_t n);       /* n frames of 1/50 second, at 60 Hz too */
/* Frames of 1/50 second, in 1/256, since the last call. */
uint16_t time_passed(void);

/* What the next interrupt sends: SPRITES sprites of 5 bytes. Fill them, then set
 * picture_ready. */
#define SPRITES       16
extern uint8_t sprite_bytes[SPRITES * 5];
extern volatile uint8_t picture_ready;

extern pic_t picture_at;            /* for pic_get, which cannot write to a bank */
extern uint8_t scenes_bad;          /* the scenes could not be read */
void scenes_load(void);             /* from the NEX to PAGE_SCENES, once */
extern uint8_t stream[8192 / 8];    /* one packed stream */

/* --- main memory: keys.c ---------------------------------------------------*/

uint8_t keys_read(uint8_t who);     /* KEY_* of rules.h, for player 0 or 1 */
/* The character of the key that is down, as INKEY$ gives it with CAPS LOCK on, or 0. */
uint8_t key_char(void);

/* --- main memory: sound.c --------------------------------------------------*/

void sound_start(void);             /* the copper's list */
void sound_frame(void);             /* from the interrupt */
void sound_fill(void);              /* makes samples ahead: once for each frame */
void sound_stop(void);
uint8_t sound_busy(void);
void sound_play(uint16_t first, uint16_t second);   /* SOUND_*, and another one after it or 0 */
void sound_tone(uint16_t half, uint8_t halves);     /* T-states of half a cycle, and how many */
void sound_wait(void);              /* until it is over */

/* --- bank view: draw.c, the picture on Layer 2 ------------------------------*/

enum { SCENE_TITLE, SCENE_LEVEL, SCENE_END = 9, SCENE_NAME };

void *draw_start(void);             /* once */
void *draw_scene(uint8_t n);        /* unpacks it, and shows it dark */
void *draw_fade(uint8_t bright);    /* 0 dark to 8 */
void *fade_in(void);
void *fade_out(void);
void *draw_logo(void);              /* cell has it */
void *draw_glow(uint8_t at);        /* the colour of the logo, 0 to 255 */
void *draw_cells(void);             /* the scenery that changed */
void *draw_step(void);              /* the same, for one step of the rules */
void *draw_border(void);            /* the fences go on to the edges */

/* A text: fill write_* and call draw_text. It is at text_at in the BASIC program, or at
 * write_from when that is not 0. */
#define INK_PAPER     8             /* + ink: dark, for the paper of the name */
extern const char *write_from;
extern uint16_t write_x;
extern uint8_t write_y, write_n, write_ink;
void *draw_text(void);

/* --- bank view: view.c, the men and the shot -------------------------------*/

void *view_start(void);             /* once, after draw_start */
void *view_level(void);             /* the screen of a new level */
void *view_step(void);              /* the rules made a step: show it from now on */
void *view_make(void *time);        /* the next picture, `time` later than the last */
void *view_clear(void);             /* no sprites */

/* --- bank front ------------------------------------------------------------*/

extern char best_name[5][21];
extern uint16_t best_score[5];
void *front_start(void);            /* the names of the original */
void *front_title(void);            /* returns when a game starts */
void *front_end(void);              /* the scores, then the hall of fame */

void write(uint16_t line, uint8_t k, uint16_t x, uint8_t y, uint8_t ink);  /* string k of a line */
void write_text(const char *s, uint8_t n, uint16_t x, uint8_t y, uint8_t ink);
extern char digits[5];             /* for a short text: every bank can read it */
uint8_t number(uint16_t n, char *to);   /* its digits. Returns how many */

#endif
