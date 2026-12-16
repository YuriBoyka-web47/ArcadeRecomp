# 19XX: The War Against Destiny: progress

## How it is made (2026-12-06)

- **The ROM set** `19xxu` (USA 951207), from the Internet Archive's VintageArcade item (a download). MAME's parent set, `19xx`, is the European 960104 one: not this. Every file's CRC32
  is MAME's (`cps2.cpp`, `ROM_START( 19xxu )`), the key's too. Graphics in two rows: four 512 KB files at 0 and four 2 MB
  files at 0x800000 (`graphics =` with `@800000`: the new `@ADDRESS` syntax of `machine/romset.cpp`, the gap between
  the rows left empty); two buttons (`cps2_2p2b`); Capcom's sound driver 1.05B (translated, not rewritten).
- **Other sets**: `19xxar1` (Asia 951207) and `19xxjr2` (Japan 951207) are the same release: their programs differ from
  the USA one in the header only (0000C0, 0000C8, 0000CA, 0000CC, found by comparing the deciphered programs and the
  chips' views word by word). Both are `other_set`, and `online_words` has those four, which is what lets them play
  online against the USA set (`JOIN_ROM` runs of `check-online`, both passed). The later sets (960104 and the Japanese
  951225 and 960104 ones, the Hispanic and Brazilian 951218) are other revisions, and are not taken.
- **The picture is vertical** (`ROT270`): the board draws it lying on its side, and `game.vertical = true` stands it up,
  as Dimahoo does.
- **The toolkit change**: `graphics =` may put `@ADDRESS` before a group of files in the middle of the list, for a game
  whose second row of ROMs starts above the end of the first (`machine/romset.h`, `RomFile::at`).

## Game facts (all in `src/x19xx.h`, each with how it was found)

- A5 = FF8000. Credits, the game's own free play (coin mode 0x24 of the test menu), the settings record and the
  variables it is copied into by 0139A8 (hook at its return, 001526): number of players (ships), difficulty, bombs,
  extend, continue, demo sound. The test menu's pages were stepped for every option.
- The game's state: the last music asked for (a byte, found with `CPS2RECOMP_SOUNDTRACK_LOG` through a whole game), the
  scene word (0C a stage set up, 18 played), the demonstration flag, who plays, and the stage (byte A5-322C, 0 to 7).
  A game's start puts the stage from a table at the end of 082D3C (hook at 082DC0): that is where "Start at stage"
  and the modes' stage go in.
- A player's record (tasks of 0x100 from FF8244): kind (1 playing, 2 blown up, 3 coming back), the place as 16.16
  numbers (+20 across, +24 up), the hit box table's offset (+3A) into the program from 200000, the hit word (+40, tested
  at 007B82: the invincibility hook), spare ships (+A8), bombs (+C1; the bomb hook at 007FC4), the score (BCD, +C2).
- The enemies' bodies and shots are in lists the collision engine at 00E48A walks (their chains at +5C and +32 in A5-71C,
  -718, -728 and -726): the hit boxes shown are read from them (`src/modes.cpp`), tables of (offset, size) pairs.
- The boss: the stage's music is a boss's from its start (11 to 19), which is how training mode and the boss rush know
  one has come.

## What it has

Free play (the board's own), straight to the title, the board's settings (Board page: difficulty, ships, bombs, extra
ships, continue, demo sound), cheats (infinite ships, infinite bombs, invincibility for each player), start at stage
(eight), true hit boxes for the ships, the enemies' bodies and their shots, and the shoot-'em-up modes of the
toolkit's `shmup/`: training mode (any stage from its start or its boss, the machine, ships and bombs, the summaries),
score attack, caravan, boss rush, the stage viewer and attract mode. The custom soundtrack's songs are named
(`src/music.cpp`: the title, the choice of machine, the briefing, stages 1 to 6 and the bosses heard in 100,000 frames of
made-up play, the stage clear). The picture stands upright. Not done: the readout page (this game has no gauge to
show), and songs not heard are listed by number only.

## Checks (2026-12-06)

- `make GAME=x19xx check FRAMES=40000 MOVIE=games/x19xx/movies/ladder.txt ARGS="--features free_play,invincible"`: the
  translated code does what the interpreter does, and two runs are alike (40,000 frames).
- `check FRAMES=12000` with the versus movie (two players): the same.
- `check-blocks` with the ladder movie, 40,000 frames: 261 million translated blocks checked against the interpreter,
  and 200 million of the sound driver's.
- `check-release FRAMES=40000`: passes (8 frames differ between the interpreted and the translated build by design:
  interrupts between instructions, not blocks).
- `check-rollback` (three ways, 400 rollbacks over 3,000 frames) and `check-online` (2,998 frames, names and chat, the
  match as every player's controls replayed): pass. With `JOIN_ROM` the Asian and the Japanese sets join a USA host
  and the logs and the replay are the same.
- **No interpreter fallback**: after `make explore` (9,736 entries) and the added runs (the ladder and versus movies,
  made-up ladders, 60,000 frames of attract, the test menu, every mode: training, score attack, caravan, boss rush,
  the stage viewer, attract mode) none of `--stats` runs leaves an instruction to the interpreter (11 entries are left
  to it at translation: data a guess took for code).
- Features off = no sources: the interpreted run (6,000 frames, empty settings) has the same `--hash-log` with the
  game's `src/` as with it moved aside.
- Save state: a run saved at frame 3000 and a run loaded from it give the same hashes from 3001 on. Run-ahead 1 and 2
  give the same hash log as 0.
- Board: every choice puts its value in its variable at boot (difficulty 1-8, ships 2-5, bombs 0-3, extra ships,
  continue, demo sound), and the spare ships on the panel follow the ships choice.
- Launcher: the three pages drawn without a window look right.
- `make check` and `tools/audit.sh`: pass (exit 0).

## Not checked by a person

Nobody has played it by hand: not the controls' feel, not the modes in a window (headless runs only, with the pictures
the program makes for the window: `--present-every`), not the sound (never listened to), not online play between two
machines (`check-online` plays two copies on one, and `JOIN_ROM` the other two sets against the USA one). Stages 7 and 8
and their bosses were not reached by made-up play (the made-up play got through six stages in 100,000 frames), so their
songs are not named, and the boss rush's way to those bosses is as the boss rule above says, not seen.
