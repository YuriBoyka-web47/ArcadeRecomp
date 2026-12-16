# Street Fighter II: Champion Edition (Japan): progress

The Japanese release of 1992-05-13 (ROM set `sf2cejb`), on the classic CPS-1 board. Added 2026-12-03 (issue #593) as the
World release is made ([its PROGRESS.md](../sf2ce/PROGRESS.md) says how, and what the board is): Super Street Fighter II
Turbo's sources (`sources = ssf2t`) with a `family.h` of its own.

## What is this game's own

- **The set**: from the Internet Archive's VintageArcade item; every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( sf2cejb )`).
  The graphics, the sound program and the samples are the World's, under other names; two of the three program files differ.
- **The program is the World's with its code moved**, though compared byte for byte 46% of its words differ:
  `tools/portmap.py` places 98.7% of the World's instructions here (27,814 of 28,194), and its work RAM is the World's,
  variable for variable (all 584 the two programs' matched instructions name). So `family.h` is the World's list carried through that map, with the colours'
  tables (0A5E58 and 098352, the same bytes as the World's) and the guard's (0971CA).
- **The region** (A5+2BE) is 0: the bosses' Japanese names, the Japanese quotes and the warning. The settings routine (0016F8)
  then reads one more DIP switch, B's bit 3, into A5+319: versus on one credit, and nobody joins a game being played.
  It is on the Board page (`board_one_credit`); it was seen both ways (off, a second player joins; on, Start does nothing).
- **The introduction** is about 100 frames sooner than the World's, so one of Side art's pictures is at another frame.
- **Translated code**: the World's entries moved by portmap, then `make explore` and recorded runs: 3,094 entries, 53,067
  instructions. Like the World's it runs small routines it writes into video RAM, which only the interpreter can run.
- **Versions**: `version_of = sf2ce` has the launcher list it in Champion Edition's tile. Of the other Japanese
  dates, `sf2cejc` (920803) is [a game of its own](../sf2cejc/PROGRESS.md), and `sf2cej` (920322), another program, is refused.

## The checks (2026-12-03)

- `check` over the ladder (52,000 frames, `free_play,no_damage,one_hit`: to the ending) and the versus movie (12,000): ok.
- `check-blocks` over the ladder: 402,621,929 translated blocks checked against the interpreter, and 56,350,260 of the
  sound driver's.
- `check-rewrites`: CameraAcross, CameraUp and KeepIn on the ladder, versus and two made-up games, none differed.
- `check-rollback` (the Ball battle too), `check-online`, `check-rewind` and `check-run-ahead`: ok.
- `check-widescreen`: every stage painted to both ends (at most 14 columns short, under the 20 allowed).
- `check-release FRAMES=40000`: ok.
- By hand: on the interpreter, of the ROM's own instructions, 25 in the ladder and 1 in 20,000 frames of attract mode (added
  to the entries since), none in versus and the test menu; pictures of the ladder, versus, training mode and Side art.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (neither are the World's).
