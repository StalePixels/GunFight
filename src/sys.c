/* The interrupt, the time, bytes of the player's file, and texts. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "file/file.h"
#include "irq/irq.h"
#include "game.h"

volatile uint8_t ticks;
uint8_t hz60;
uint8_t sprite_bytes[SPRITES * 5];
volatile uint8_t picture_ready;
pic_t picture_at;
uint8_t scenes_bad;
uint8_t stream[8192 / 8];

const char *write_from;
uint16_t write_x;
uint8_t write_y, write_n, write_ink;

char digits[5];
char best_name[5][21];
uint16_t best_score[5];

uint16_t basic_size = LEN_BASIC;

static uint8_t vectors[64];
static uint8_t last_tick, third;

static uint8_t tape8(uint16_t at)
{
    ZXN_WRITE_MMU3(PAGE_TAPE + (uint8_t)(at >> 13));
    return *SP_PTR(WIN_B + (at & 0x1FFF));
}

uint8_t basic8(uint16_t at) { return tape8(DAT_BASIC + at); }

#define CODE_FIRST 31832                /* the address of the machine code */
uint8_t code8(uint16_t address) { return tape8(address - (CODE_FIRST - DAT_CODE)); }

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld hl,_sprite_bytes
    ld bc,0x5057                ; 80 bytes
    otir
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint8_t n;

    IO_SPRITE_SLOT = 0;
    for (n = 0; n != SPRITES * 5; ++n)
        IO_SPRITE_ATTRIBUTE = sprite_bytes[n];
}
 */

static void frame(void)
{
    if (picture_ready) {
        sprites_send();
        picture_ready = 0;
    }
    sound_frame();
    ++ticks;
}

void tick_wait(void)
{
    uint8_t t = ticks;

    sound_fill();
    while (t == ticks)
        intrinsic_halt();
}

uint16_t time_passed(void)
{
    uint16_t t = 0;

    for (; last_tick != ticks; ++last_tick) {
        if (!hz60) {
            t += 256;
            continue;
        }
        t += 213;
        if (++third == 3) {
            third = 0;
            ++t;
        }
    }
    return t;
}

void frames_wait(uint16_t n)
{
    uint8_t sixth = 5;

    for (; n; --n) {
        tick_wait();
        if (hz60 && !--sixth) {
            sixth = 5;
            tick_wait();
        }
    }
}

/* The file is before the data of SPO/OGE in the NEX. */
void scenes_load(void)
{
    uint32_t left = SCENES_SIZE;
    uint16_t n;
    uint8_t page = PAGE_SCENES, *to = SP_PTR(WIN_B);

    scenes_bad = sp_nex_data_seek(0 - left);
    while (left && !scenes_bad) {
        n = left > sizeof stream ? sizeof stream : (uint16_t)left;
        scenes_bad = sp_nex_data_read(stream, n) != n;
        ZXN_WRITE_MMU3(page);
        memcpy(to, stream, n);
        ZXN_WRITE_MMU3(11);
        to += n;
        if (to == SP_PTR(WIN_B + 0x2000)) {
            to = SP_PTR(WIN_B);
            ++page;
        }
        left -= n;
    }
}

void write(uint16_t line, uint8_t k, uint16_t x, uint8_t y, uint8_t ink)
{
    text_find(line, k);
    write_text(0, text_len, x, y, ink);
}

void write_text(const char *s, uint8_t n, uint16_t x, uint8_t y, uint8_t ink)
{
    write_from = s;
    write_n = n;
    write_x = x;
    write_y = y;
    write_ink = ink;
    sp_far16(draw_text, VIEW);
}

uint8_t number(uint16_t n, char *to)
{
    char low[5];                        /* the last digit first */
    uint8_t k = 0, i;

    do {
        low[k++] = '0' + n % 10;
        n /= 10;
    } while (n);
    for (i = k; i; )
        *to++ = low[--i];
    return k;
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    sound_start();
    sp_irq_im2_on(table, frame);
}
