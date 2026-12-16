# 1941: Counter Attack: where it stands

`1941u` (USA 900227), Capcom 1990, CPS-1 (CPS-B-05, 68000 at 10 MHz, Z80 + OKI MSM6295), in the cps2recomp collection as
`games/1941`. The board is the toolkit's `cps1-classic` (as Final Fight, Ghouls'n Ghosts and Captain Commando). The picture
is a vertical monitor's on its side (`game.vertical`); the Display page turns it upright.

## Native and emulated

- The 68000 and Z80 programs are translated (no interpreter fallback in the ladder, versus, made-up play or attract).
  The one instruction the translator did not have, `move #imm,ccr` (the collision tests end with it), is now translated
  (`tools/m68k.py`, the toolkit's, 16 cycles as the interpreter's).
- Video: native (`video_writes` in game.cfg from the census), the board's drawing kept as the reference.
- Sound: the CPS-1's own chips, as the other CPS-1 ports.

## Facts found (all from dumps, watches and traces of this ROM; names in `src/counter.h`)

- Task kernel at 0822, 16 tasks of 0x20 bytes from FF0000, A5 = FF8000.
- Inputs read at 000644 (800018 coins and starts, 800000 players, switches 80001A/1C/1E into A5-7295/-7296/-7293).
- Free play: switch bank C bit 2, worked out once at boot (003A64, 003A6E: A5-7282); Start then takes no credit (0069CE).
  The port puts the switch's value in at each frame once the board is up. Credits: FF0D58 (word).
- A game is on: byte FF0D82. Phase: byte FF0D13 (2 the mission's card, 4 the stage, 6 its end).
- The stage: its place in the order, A5-7204 (FF0DFC, 0 to 5), and its mission, A5-7253 (FF0DAD). The missions run
  [1, 2, 0, 3, 4, 5] (table at 00847A; 008EDE for a start at a place). 008E8A, after the board puts both as a game
  begins, is where Start at stage and the modes put theirs. Names (from the mission cards): 1 Sea Base, 2 Fortified Zone,
  3 The Atlantic, 4 The City, 5 Air Battle, 6 The Final Battle. A stage takes about 17,000 frames.
- Ships: objects of 0x80 bytes at FF141C and FF149C (+10 x across the 224 raster lines, 0x20 to 0xE0; +14 y; +24/+26 half
  sizes, 4 and 4: the true hit box). Vitality: FF0DA5/FF0DA7 (most FF0DA4/FF0DA6, 3 or 4 from switch B bit 7); a hit takes
  one at 00BD9C/00CFB8 and below 0 the plane is lost. Mega Crush costs one (00C2EA, 00D874).
- Hits: the box test is 001DB0; enemies are tested against the player's shots at 001C9C and 001BB6, and objects (an enemy's
  shots and bodies) against the ships at 001A9A and 001B50 (001D2E is never called). Boxes are x/y at +10/+14 with +24/+26
  half sizes, moved by the scroll words for the objects kept to the ground (+28 = 1 or 2). Shots are the boxes up to 3 by 3.
- Scores: BCD longs at FF0DB6 (player 1) and FF0DBA; the rank (the difficulty that rises with time): FF0E9E.
- Sound: commands queue at A5-6F64 and 0054E6 hands them to the Z80. The song table is at 0x1005 of the sound ROM (0x59
  entries of 2 bytes, songs 0x3F to 0x58). Bosses begin with 48, 49, 42, 4D, 58 and 4E (and the Final Battle's 50, 52, 53);
  the mission songs are 41, 44, 40, 45, 46, 47 and 4A plays as a mission begins.
- The CPS-1's object list is in video RAM; `Machine::ObjectsToCome` (the toolkit's, for the hit boxes' timing) now gives it.

## Features (`--list-features`)

Free play (Enhanced), straight to the title, start at stage, cheats (full vitality, free Mega Crush, invincibility for each
player), the training mode (stage, begin at its boss, ships as vitality; readout of vitality and rank; summaries), hit boxes
(plane, bodies, shots), score attack, caravan, boss rush, stage viewer, attract mode, custom soundtrack, the Board page (the
DIP switches by name), slowdown.

## Not done

- The World (`1941`) and Japanese (`1941j`) sets: the World program differs from the USA's throughout (not a region word).
- The shot's power level (the HUD's NORMAL) and the Mega Crush's count are not found: the training mode has no Power row and
  no Bombs row.
- Nobody has played it by hand; the sound has not been listened to; no window was opened (headless runs only).

## Checks (all on the final sources, the mini; the Air's queue was backed up, so they ran here)

- `check` versus movie, 12,000 frames: translated code = interpreter; two runs alike.
- `check` ladder movie (free_play, invincible, invincible_2; Start at 1300, then moving and shooting through all six
  missions and the game over, 125,000 frames): translated code = interpreter; two runs alike.
- `check-blocks` with the ladder, 40,000 frames: 133,412,033 translated blocks checked against the interpreter, and
  59,766,294 of the sound driver's; the recompiler has 0 left to the interpreter.
- `check-release` 40,000 frames: passes (28,059 frames differ between the interpreted and translated builds by design:
  interrupts between instructions, not blocks).
- `check-rollback` (400 rollbacks over 3,000 frames, every cheat and feature on, drawn and not drawn) and `check-online`
  (2,997 frames, names and chat, the match as an offline replay): pass.
- `make check` (the whole repository) and `tools/audit.sh` (exit 0, 1,857 files): pass.
- By hand: `--stats` over the ladder (60,000 frames), versus, made-up play for one and two players, 20,000 frames of
  attract, the test menu, and each mode (training at its boss and at the last stage, score attack, caravan, boss rush, the
  stage viewer, attract): no 68000 instruction outside the translation; the sound driver's 0. Features off = no sources:
  8,000 frames of a coin-in game with `--cpu interp` give byte-identical hash logs with and without `src/`. A save state at
  3,000 loaded into a fresh run: frames 3,001 to 6,000 alike. Run-ahead 1 and 2: the same hash log as off. Every Board
  choice read back from the switches the board stored (difficulty, level up timer, bullet speed, vitality, continue, demo
  sound, two coins). The launcher's three pages drawn with no window. Start at stage and training at stage 6 reach that
  stage (FF0DFC = 5, mission 5).
