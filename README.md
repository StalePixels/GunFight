# Gun Fight Enhancer

A mod of the 1984 Spectrum game Gun Fight for the ZX Spectrum Next. Two players at one keyboard, eight levels, one bullet at a time. The rules and their timing are those of the original. The pictures, the movement and the levels' landscapes are new. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="320" height="256" alt="The title"> <img src="docs/screenshots/desert.png" width="320" height="256" alt="Level 1: player one fires"> <img src="docs/screenshots/cowboy-inn.png" width="320" height="256" alt="Level 8: the inn">

## Get the game

The game is on SPUN, the Next's package manager: [Gun Fight Enhancer](https://spun.nextbestnetwork.com/catalogue/z8ska0). On a Next with SPUN:

```
.spun get z8ska0
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/z8ska0/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/gun_fight](https://www.stalepixels.com/dev/spooge/gun_fight/).

## Start it

Open `GunFight.nex` in the NextZXOS Browser. The first run downloads the original tape file through the Next's WiFi and saves it as `Gun Fight.TAP`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Play

S starts a game.

| | Player one, left | Player two, right |
|---|---|---|
| up | Q | P |
| down | A | ENTER |
| draw the gun | X | M |
| fire | Z | SYMBOL SHIFT |

A man who walks puts his gun away, so draw it again before you fire. Nobody moves while a bullet flies. It stops at the first thing it meets, and that thing is gone. A hit is worth 100 points on level 1, 200 on level 2, up to 800 on level 8, and ends the level.

After level 8, a player with a score for the hall of fame types a name. It has 20 characters, so fill it up with spaces.

## What is different from the original

- The original stops with an error after every full game, when it moves the scores of the hall of fame down. Here they move, and the game goes on.
- The time to draw a level is not copied. In the original it is up to five seconds.
- When you type a name, a new key counts at once. The original looks at the keyboard about twice a second.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/GunFight.nex` and `make release` builds `build/release/GunFight.nex`. `make -j4` is faster. The build does not need the original tape file.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
