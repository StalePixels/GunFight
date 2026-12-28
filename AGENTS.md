# GunFight

A mod for the ZX Spectrum Next of the Spectrum game Gun Fight. The NEX downloads the original tape and reads its characters, levels, texts and sounds from it. The engine is our own, in C for z88dk with zsdcc, on the framework at `lib/gitinit2gameshit` (the `sp_` functions) and on SPO/OGE, the start-up that `spooge.py` made.

## Where to read

- `docs/map.md`: the original. Its tape, pictures, levels, rules, faults, sounds and times. Every number in the rules comes from there.
- `src/game.h`: the page plan, and the interface of each file.
- `src/rules/rules.h`: the state and the steps of the rules.
- `src/spooge.h`, `src/disk/disk.h`: the memory plan, the results and the interface of SPO/OGE.
- `test/README.md`: the tests.
- The framework's `README.md`, `docs/tools.md`, `docs/getting-started.md`, and the doc of each library folder. Read a folder's doc before you call its functions: it gives each function's arguments, the MMU slots and registers it changes, the library functions it calls, and where it may be linked.

## The program

| File | What it does |
|---|---|
| `src/main.c` | start-up, the order of the scenes, the time |
| `src/sys.c` | the interrupt, the frame count, bytes of the tape, the packed scenes, texts |
| `src/keys.c` | the keyboard |
| `src/sound.c` | tones to samples, and the copper that plays them |
| `src/rules/rules.c` | bank `rules`: turns, walking, the shot |
| `src/rules/scene.c` | bank `rules`: reads a level from the BASIC program on the tape |
| `src/rules/state.c`, `text.c`, `sweep.c` | main memory: the state, the strings of the BASIC program, the tones of each sound |
| `src/view/draw.c` | bank `view`: Layer 2, the scenery, letters, the logo, the fade |
| `src/view/view.c` | bank `view`: the sprites |
| `src/front/front.c` | bank `front`: title, end, hall of fame |

`src/boot/`, `src/disk/`, `src/spooge.h`, `spooge.mk` and `tools/config.py`, `originals.py`, `pack.py`, `pictures.py` and `masks.py` are as `spooge.py` made them. Do not edit them.

### Rules

The rules have no hardware in them, so `test/rules` builds them for the computer. They work on `cell` and `attr`, the characters and colours of the original's screen, because a shot stops at colours. `rules_step` does one step and says in `step` what it was and how long the original takes for it. Keep the faults that `docs/map.md` lists.

`scene.c` reads the PRINT items of the original as the description of a level, and of a man in each pose. It knows only the words that those lines use. Never write a level, the characters of a man or a text of the game in our source.

### Time

`main.c` runs one step, then shows pictures until the time of that step has gone. Times are in 1/256 of 1/50 second. At 60 Hz a frame counts for 5/6. A sound is as long as its step, or shorter.

### Picture

Layer 2 has 320 x 256 pixels. The original's screen is the 256 x 192 pixels from 32, 32, without its two rows of scores, which are in the sky above.

- `data/scenes.bin` has the backgrounds. They are in RAM from the start, packed. `draw_scene` unpacks one to `PAGE_CLEAN` and copies it to Layer 2. A cell that becomes empty comes back from `PAGE_CLEAN`.
- `draw_cells` draws each cell that is not what it was. The men, guns and shots in `cell` are not drawn: they are sprites.
- A picture of the field has values 128 to 135 for the ink and 136 to 143 for the paper. `cell_draw` moves them to the ramp of the cell's own colours. Every scene has the ramps of the 8 inks at 128 to 191. The logo uses 240 to 247.
- A cell with ink and paper the same shows nothing, as in the original. Level 7 has only those.
- The sprites have 8-bit patterns, all in pattern RAM from the start. The interrupt sends the list of `sprite_bytes` when `picture_ready` is set.

### Sound

`sweep.c` gives the tones of a sound from the numbers in the original's routine. `sound.c` makes one sample for each video line, two frames ahead, so call `tick_wait` or `sound_fill` at least once a frame. The interrupt puts them in the copper's list, and the copper writes them to the DAC.

### Things to keep in mind

- MMU2 and MMU3 are windows, and each function maps them for itself. `basic8`, `code8` and so `text_find` and `sound_fill` change MMU3.
- A read of the card needs pages 10 and 11 in MMU2 and MMU3.
- `pic_get` writes its result with another page in MMU7, so the result is in main memory (`picture_at`).
- A library function that SPO/OGE and a bank of ours both call is in `src/main.lst`. `sp.py audit` finds a call from one bank to another.

## The pictures

`tools/art/men.py` paints the men and the scenery over the original's pixels, to `art/`, which git ignores. `tools/art/scenes.py` draws the backgrounds from nothing, and writes `data/scenes.bin` and `src/scenes.h`, which git has. `tools/art/colours.py` has all the colours. They need Pillow, and `men.py` needs the tape in `original/`:

```
tools/art/men.py
tools/masks.py palette men art/men/one.png
tools/masks.py palette field art/field/all.png
tools/masks.py make
tools/art/scenes.py
```

`src/view/view.c` has the indexes of the smoke, fire and shadow from `colours.py`.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/GunFight.nex`. `make release` builds `build/release/GunFight.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.
