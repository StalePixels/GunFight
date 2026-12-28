# Tests

The tests need the original at `original/Gun Fight.TAP`. Results are in `build/test/`. Set these variables; a test stops and names the one that is missing.

| Variable | What it is |
|---|---|
| `GF_ROMS` | a folder with MAME's ROM set `spectrum` |
| `PINESY` | the Pinesy binary, when it is not in its usual place |
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `GF_IMAGES` | a folder for the clones of the SD card |

## The rules against the original

```
test/rules/run.py
test/rules/run.py 4.1 8.2
```

`host.c` runs the rules on the computer, with two players that aim, and writes their keys to a file. `original.lua` gives the same keys to the original on a 48K Spectrum in MAME. At each turn the screens, without the rows of the lower screen, and the random seed must be the same. The time of each turn is compared too. `LEVEL.SEED` names a game. With no name, it plays two games from each level.

## The program

```
make
test/next/play.py
test/next/play.py --release 1.1
```

`play.py` starts the NEX from NextZXOS on an SD card image in MAME. `play.lua` presses S, then gives the program the keys of the same games. At each turn, `cell`, `attr`, the rows, the scores and the seed in the program's memory must be those of the rules on the computer. It also says how many frames had a new picture, and how long the turns took.

`end.py` plays the last shot of level 8, types a name, and looks at the hall of fame.

`run.py` runs one probe. This one starts with no tape on the card, so the program downloads it from the server, and then plays a game:

```
GF_KEYS=build/test/next/1.1.keys test/next/run.py test/next/play.lua 90 TAPE=no
```

`sound.py` compares the samples of the first sounds of a game with the tones of the original.

## The map

`tools/map/check.py` decodes every item of `tools/map/map.json`, and lists the bytes of the tape that are in none.
