# The map of the original

`Gun Fight.TAP`, 16575 bytes, CRC32 0xC37E2E72: a game for two players, written in BASIC with a small block of graphics and machine code, for a 48K Spectrum. It came as a listing in a magazine in December 1984.

`tools/map/map.json` has the items, and `tools/map/check.py` decodes them all to `build/map/`. `tools/map/tape.py FILE` lists the BASIC programs. An offset here is a place in the file.

## The tape

Each block has its length (2 bytes), a flag, the data and a checksum.

| Data at | Length | Name | What it is |
|---|---|---|---|
| 24 | 341 | Loader | BASIC: loads the two blocks of bytes, then the game |
| 390 | 618 | GUN FIGHT | loads to 31832: 40 characters of the men, 8 more places, the sounds |
| 1033 | 168 | GF UDGs | loads to 65368: the 21 user defined graphics |
| 1226 | 7572 | GUN FIGHT | BASIC: the game. It starts at line 5 |
| 8823 | 5838 | Loader2 | BASIC: makes the block at 390 from DATA. The game does not load it |
| 14686 | 1888 | Loader3 | BASIC: makes the block at 1033 from DATA. The game does not load it |

There is no loading screen.

## Pictures

All are characters of 8 x 8 pixels, one bit for a pixel, 8 bytes from the top.

### The men: 390, 40 characters from code 32

The game sets the font to them (CHARS at 31576). A man is 2 characters wide and 5 high. The PRINT of one line shows him, with a string of two characters for each row, and `x1` or `x2` as the row of his hat. The line has the inks too, and clears the cells that he leaves. `man_print` in `src/rules/scene.c` reads it.

| Pose | Player one | Player two |
|---|---|---|
| going up | 3000 | 5000 |
| going down | 3010 | 5010 |
| with his gun out | 3020 | 5020 |

Both men have the same characters when they walk. With the gun out, one is the other mirrored. Codes 72 and up in this font are blank, and the game prints `H` in it to clear a cell.

### The UDGs: 1033, A to U

| UDG | What |
|---|---|
| A B | the sheet of a wagon. It stands on two C |
| C | brick |
| D F, E G | a cactus, 2 x 2 |
| H | a tuft |
| I, J | the gun of player two, of player one |
| K, N | the shot of player two, of player one |
| L, M | the fire of player two's gun; the fire of player one's gun and of each hit |
| O P Q | rubble, for walls and fences |
| R T, S U | the doors of the inn, 2 x 2 |

The title is made of the Spectrum's block graphics, in line 1010.

## The levels

There is no table of levels. Level `n` is drawn by the PRINT items of the BASIC lines from 7000 + 50 * n to the next GO TO. `src/rules/scene.c` reads them as the description of the level. They use AT, INK, PAPER, strings, `AND RND > x` after a string, the comma of PRINT (spaces to column 16 or 32), and one loop of `a`. The variables are t = 0, u = 1, v = 2, r = 3, j = 6.

| Level | Border | What |
|---|---|---|
| 1 | 2 | cacti, a wagon, two thin walls with holes |
| 2 | 1 | the same with other colours, and spaces of ink 2 in row 9, columns 9 to 15 |
| 3 | 3 | thicker walls |
| 4 | 5 | walls of up to ten cells |
| 5 | 0 | 50 stones, each with a random place and ink. Ink 0 is not visible |
| 6 | 5 | nothing |
| 7 | 4 | as level 3, all in black on black |
| 8 | 1 | an inn between two walls |

Each level is the same in every game: see "Random numbers".

## The rules

The field has 24 rows of 32 cells. The men are at columns 0 and 1, and 30 and 31. `row` is the row of a man's hat.

**Turns.** The players take turns, player one first. A turn is one of these, tested in this order:

1. The gun key: he takes his gun out. The picture with the gun shows, and the gun is a cell beside him, in `row` + 2, at column 2 or 29.
2. The fire key, with the gun out: he shoots. Nobody moves while the shot flies. Then he can still move in the same turn.
3. Up, when `row` is 6 or more, or down, when it is less than 16: he goes one cell. His gun is away after that. Both keys together do nothing.

**The keys.** Up, down, gun, fire: Q A X Z for player one, and P ENTER M SYMBOL SHIFT for player two. The game compares the whole port with one number, so a key counts only when no other key of its half row is down. The numbers need a port that reads 255 with no key down, as on an Issue 2 machine.

**The shot.** It starts at column 3 or 28 in `row` + 2 with a fire picture, then goes one cell at a time to the other side. In each cell it looks at the colours:

- Ink 5 on black: it goes on, and whatever was in the cell is gone.
- Any other colours: it stops, and the cell is empty after that. Player one's shot leaves a tuft (UDG H) of ink 5. When the cell is in the other man's columns (30 or more; 3 or less) and in one of his five rows, he is hit.

A hit gives 100 points * the level, and the next level starts with both men in their places: rows 15 and 6, guns out.

**After level 8** the scores show, with 200 short beeps. Then each player with a score that is not below the fifth of the table types a name of 20 characters. There is no key to end it earlier.

**The table** starts with five names (the strings of line 20) and 1800, 1600, 1400, 1200, 1000. It lasts until the machine is off. The first of it is the high score.

## Faults that a player can see

- The two cells that a man leaves keep the ink of his legs. They are empty, and they stop a shot.
- The row of spaces in level 2 stops a shot too.
- Player one's shot takes away player two's gun when it goes past in that row, because that gun has ink 5. Player one's gun has ink 7, and a shot that meets it is a hit.
- Line 8525 has `a(a)` where it needs `s(a)`. The game stops there with an error when a score comes in above the last place. The scores of the two players are 3600 together, so one of them always has 1800 or more, and every complete game ends in that error. GunFight moves the scores down as they were meant to.

## Random numbers

The ROM's: `seed = (seed + 1) * 75 mod 65537 - 1`, and RND is seed / 65536. The game calls its sounds with `RANDOMIZE USR address`, and the routine returns the low byte of its own address. So the seed is 94 at the start of a game, 200 after a shot, 250 after a hit, 44 after the scenery and 144 before a name. A level's scenery always follows one of these.

## Sounds

Five routines, 50 bytes apart, from 32200 (offset 758). They are the same but for their numbers: B at +1, HL at +4, DE at +7. Each calls the ROM's beeper with DE and with HL from its first value, while HL is below the number at +17, and does all of that B times.

The step from one HL to the next is meant to be a number in the routine, but `LD (BC),A` is there in its place. So the step is what the beeper leaves in BC: 8 + the border colour, and 256 more when HL is 256 or more. The sounds are different on each level.

| Address | B | HL | DE | When |
|---|---|---|---|---|
| 32200 | 1 | 20 | 7 | a shot, what it meets, a letter of a name |
| 32250 | 1 | 20 | 10 | a hit, after 32200 |
| 32300 | 1 | 100 | 50 | a level is drawn |
| 32350 | 10 | 20 | 8 | a game starts |
| 32400 | 1 | 0 | 200 | a name for the table |

A tone has DE + 1 cycles, and half a cycle is HL * 4 + 120 T-states.

The end has 200 times `BEEP .005, RND * 60`.

## Time

BASIC runs as fast as it can, so each thing has its own time. In T-states of the 3.5 MHz machine, 69888 to a frame:

| What | Player one | Player two |
|---|---|---|
| a turn with nothing | 184500 | 188300 |
| a step up | 440000 | 447000 |
| a step down | 414000 | 419500 |
| the gun comes out | 262300 | 265500 |
| fire with no gun out, more | 15300 | 15300 |
| the shot starts | 120000 and the sound | the same |
| the shot goes one cell on | 104400 | 102100 |
| the shot stops | 212000 and the sound | the same |
| the shot leaves the field | 61000 | 61000 |

The original needs 35 frames for level 6 and up to 238 for level 5 to draw a level. GunFight does not copy that time. The colour of the title changes every 5.2 frames.
