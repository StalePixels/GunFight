/* Plays the rules on the computer: host ROM TAPE KEYS LEVEL [SEED TURNS]. It writes the screen
 * that the original must have at each turn, and the time of each step. With a SEED, two
 * players that aim make the keys, and KEYS gets them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules/rules.h"

#define PROGRAM  1226           /* offsets in the tape */
#define MAN_FONT 390
#define UDG      1033

static unsigned char rom[16384], tape[20000];
uint16_t basic_size = 7572;
uint8_t code8(uint16_t address) { return tape[MAN_FONT + address - 31832]; }
uint8_t basic8(uint16_t at) { return tape[PROGRAM + at]; }

static void load(const char *name, unsigned char *to, size_t n)
{
    FILE *f = fopen(name, "rb");
    if (!f)
        exit(2);
    n = fread(to, 1, n, f);         /* 0 with no ROM: its characters stay blank */
    (void)n;
    fclose(f);
}

static unsigned char screen[6912];

static void draw(int row, int col, int what, int colours)
{
    const unsigned char *from = what >= CELL_UDG ? tape + UDG + (what - CELL_UDG) * 8
        : what >= CELL_MAN ? tape + MAN_FONT + (what - CELL_MAN) * 8 : rom + 0x3D00 + what * 8;
    for (int y = 0; y < 8; ++y)
        screen[(row >> 3) << 11 | y << 8 | (row & 7) << 5 | col] = from[y];
    screen[6144 + row * 32 + col] = colours;
}

static void text(int row, int col, const char *s, int n)
{
    while (n--)
        draw(row, col++, *s++ - 32, 5);
}

static unsigned best = 1800;

static void show(int turn)
{
    char s[8];
    for (int i = 0; i < 768; ++i)
        draw(i >> 5, i & 31, cell[i], attr[i]);
    text_find(1505, 0);
    text(0, 0, (char *)tape + PROGRAM + text_at, text_len);
    text_find(1505, 1);
    static unsigned shown[2];
    static int of;
    if (of != level) {
        of = level;
        shown[0] = man[0].score;
        shown[1] = man[1].score;
    }
    text(1, 3, (char *)tape + PROGRAM + text_at, 3);
    text(1, 25, (char *)tape + PROGRAM + text_at, 3);
    int n = snprintf(s, sizeof s, "%u", shown[0]);
    text(1, 7 - n, s, n);
    n = snprintf(s, sizeof s, "%u", shown[1]);
    text(1, 29 - n, s, n);
    n = snprintf(s, sizeof s, "%u", best);
    text(1, 18 - n, s, n);
    printf("SCR %d %d %u ", turn_of ? 4003 : 2003, turn, seed);
    for (int i = 0; i < 6912; ++i)
        printf("%02x", screen[i]);
    printf("\n");
}

static const char *const names[2][4] = { { "Q", "A", "X", "Z" }, { "P", "ENTER", "M", "SYM" } };

/* The same numbers on every computer. */
static uint32_t chances;
static int chance(void)
{
    chances = chances * 1103515245u + 12345u;
    return chances >> 16 & 0x7FFF;
}

/* How far a shot of `who` from `row` comes: 1 when it meets the other man. */
static int aims(int who, int row)
{
    int c = who ? 27 : 4, d = who ? -1 : 1, other = man[!who].row;
    for (; c >= 0 && c < 32; c += d)
        if (attr[(row + 2) * 32 + c] != 5)
            return (who ? c <= 3 : c > 29) && row + 2 >= other && row + 2 < other + 5;
    return 0;
}

static int player(int who)
{
    static int goal[2] = { 10, 10 };
    int row = man[who].row;
    if (chance() % 12 == 0)
        return 1 << chance() % 4;
    if (aims(who, row) || chance() % 3 == 0)
        return man[who].pose == POSE_GUN ? KEY_FIRE : KEY_GUN;
    if (row == goal[who] || chance() % 10 == 0)
        goal[who] = 5 + chance() % 12;
    return row > goal[who] ? KEY_UP : row < goal[who] ? KEY_DOWN : 0;
}

int main(int argc, char **argv)
{
    char line[80];
    int turn = 0, turns = argc > 6 ? atoi(argv[6]) : 0;
    uint8_t keys = 0;
    FILE *f = fopen(argv[3], turns ? "w" : "r");

    load(argv[1], rom, sizeof rom);
    load(argv[2], tape, sizeof tape);
    if (turns)
        chances = atoi(argv[5]) * 7919u;
    start_level = atoi(argv[4]) - 1;
    game_new();
    level_new();
    for (;;) {
        if (turn_starts) {
            show(++turn);
            printf("STATE %d %u ", turn, seed);
            for (int i = 0; i < 768; ++i)
                printf("%02x%02x", cell[i], attr[i]);
            printf(" %d %d %d %d %d\n", level, man[0].row, man[1].row, man[0].score, man[1].score);
            if (turns) {
                if (turn == turns)
                    break;
                keys = player(turn_of);
                int n = 0;
                for (int i = 0; i < 4; ++i)
                    if (keys >> i & 1)
                        n += fprintf(f, "%s ", names[turn_of][i]);
                fprintf(f, n ? "\n" : "-\n");
            } else {
                if (!fgets(line, sizeof line, f))
                    break;
                keys = 0;
                for (char *w = strtok(line, " \n"); w; w = strtok(0, " \n"))
                    for (int i = 0; i < 4; ++i)
                        if (!strcmp(w, names[turn_of][i]))
                            keys |= 1 << i;
            }
        }
        rules_step(keys);
        printf("STEP %d %d %u %d %d\n", step.what, step.who, step.time, turn, level);
        if (step.what == STEP_HIT && !level_new()) {
            printf("OVER %u %u\n", man[0].score, man[1].score);
            break;
        }
    }
    fclose(f);
    return 0;
}
