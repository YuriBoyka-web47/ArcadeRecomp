# X-Men vs. Street Fighter (Japan): progress

The last Japanese release, of 1997-01-13 (ROM set `xmvsfj`), on the CPS-2 board. Added 2026-12-03, because strygo's EX patch is
made for it: the [European port](../xmvsf/PROGRESS.md)'s sources (`sources = xmvsf`) with a `family.h` of its own, as
[Marvel Super Heroes vs. Street Fighter's](../mshvsfj/PROGRESS.md) is.

## What is this game's own

- **The set**: every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( xmvsfj )`). Only the first two program files and the key are
  not the European set's. Some collections have an older revision under this name.
- **The program is the European one with its code moved**: `tools/portmap.py` places 99.3% of its instructions here, and the work
  RAM is the same. `family.h` lists the 37 places the sources name.
- **Translated code**: the European entries moved by portmap, then `make explore`: 685 entries, 110,056 instructions.

## The EX sets (`patched/`)

- `xmvsfex` (USA) and `xmvsfexj` (Japan), rc2. Both are made from this set, and the interpreter runs what they change.
- The damage, clock and character choice code is EX's own at the places the cheats, training mode and hidden character hook, does
  the same there, and comes back to them.
- The colours: a set's byte (`kColourChoice`) is 0 for a punch, 1 a kick, 2 the heavy punch and 3 the heavy kick. The last two are in
  a table of EX's own (its place in each set is in `family.h`), but Apocalypse has the board's two again. They are in another ROM file
  than the board's, so a PalMod-changed `xvs.05a` gives the first two sets, and the text files all four.
- Apocalypse's fight is tied to his own stage, so no mode chooses him.
- Console mode is a byte of the settings record, FFFABF (1 for on).
- At the start the port says that the instructions at 00053C, 000564 and 000682 are "not native": EX changes them, and the machine
  itself tells the native video instead (`Machine::TellVideo`).

## The English Restoration (`patched/`)

- `xmvsfre` (USA), rc1: text and pictures, with a little code that lays the text out. Its characters and colours are the game's own.
- Checked 2026-12-04: `--cpu native` and `--cpu blocks` the same over the ladder (40,000 frames, its ending too), versus (12,000) and the co-op and 2 vs 2 movies;
  `--video check` over 12,000; online's rollback.

## The checks (2026-12-03)

- The game's own set: translated and interpreted the same over the ladder (40,000 frames), versus (12,000), co-op (6,200) and
  2 vs 2 (5,200) movies, with nothing left to the interpreter. Every stage is painted to both ends in widescreen.
- Both EX sets: `--cpu native` and `--cpu blocks` the same over those four movies (30,000 frames of the ladder), over fights with
  Apocalypse and Akuma, 45,000 frames of made-up play in the console mode, and an endless battle (15,000).
- `--video check` found nothing over 12,000 frames of EX USA.
- Online's rollback gives the same game on all three sets; rewind was checked on EX USA.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the European set's).
