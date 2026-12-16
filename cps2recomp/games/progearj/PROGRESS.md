# Progear (Japan): progress

The Japanese release (*Progear no Arashi*, ROM set `progearj`, 010117). Added 2026-12-03 (issue #593). What is known of the
game, and how the port's features work, is in [the USA release's PROGRESS.md](../progear/PROGRESS.md): this game builds
its sources (`sources = progear`).

## What is this game's own

- **The set**: from the Internet Archive's VintageArcade item; every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( progearj )`),
  the key's too. The graphics, the sound program and the samples are the USA set's.
- **The program is the USA's with some of its code moved**: `tools/portmap.py` places 99.1% of the USA's instructions here
  (69,653 of 70,290), and the work RAM is the USA's, variable for variable. Of the five places in the ROM
  this game needs of the sources', one moved: the hit test of a ship, 04DF7A there and 04DFA0 here (`family.h`). The sources'
  Japanese voices, two more places, are not needed: this game speaks as it is.
- **What a player sees**: the Japanese title, warning and words on the choice of pilot and gunner.
- **Translated code**: the USA's entries moved by portmap, then `make explore` and recorded runs: 3,941 entries, 87,668
  instructions; the sound program all translated (4,205).
- **Versions**: `version_of = progear` has the launcher list it in Progear's tile. Online, a USA or Asian player and a
  Japanese one can't play each other: their programs differ.

## The checks (2026-12-03)

- `check` over the ladder movie (40,000 frames, `free_play,invincible`) and the versus movie (12,000): ok.
- `check-blocks` over the ladder: 139,857,984 translated blocks checked against the interpreter, and 136,551,871 of the
  sound driver's.
- `check-rollback`, `check-online`, `check-rewind`, `check-run-ahead` and `check-release FRAMES=40000`: ok.
- By hand: the ladder movie plays the five stages and into the second loop (100,000 frames; 7,500 instructions on the
  interpreter, their places added to the entries since); versus, attract mode and the test menu none of the 68000's.
  Training mode at stages 1 and 3 with the hit boxes, start at stages 2 and 4 with two players and stage 3 with player 2
  alone, infinite ships, and Side art's pictures, all looked at.

## Next

- Nobody has played it by hand yet, and its sound has not been listened to.
