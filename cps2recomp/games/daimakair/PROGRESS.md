# Ghouls'n Ghosts (Japan): progress

ROM set `daimakair`. Added 2026-12-04 (issue #593): [another version of that game](../ghouls/README.md), with its own program.

## What is this game's own

- **The board** is not the World's: the 68000 is at 12 MHz, not 10, the graphics are in four files with the mapper DAM63B (`gfx_map`),
  and the CPS-B registers are the same.
- **The program is another one**, so its video writes and its entries were found here. The work RAM the cheats use is the World's: each was tried.
- **DIP switch C's bits 0-3** are the stage a game starts at and its lives together (`board_start_level`); the World's has the lives only. Seen:
  4-1 starts at stage 4.
- **It starts play about 6,000 frames sooner**: the World's board tests are long. Side art's frames are its own.
- The Armour cheat, as the World's: a hit in the air can still kill Arthur.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-rollback`, `check-online`: ok.
- By hand: attract mode, the first stage, each cheat, free play, the starting stage and Side art in pictures.

## Next

- Nobody has played it by hand yet.
