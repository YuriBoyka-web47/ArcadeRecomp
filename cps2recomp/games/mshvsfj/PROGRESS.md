# Marvel Super Heroes vs. Street Fighter (Japan): progress

The last Japanese release, of 1997-07-07 (ROM set `mshvsfj`), on the CPS-2 board. Added 2026-12-03, because strygo's EX patch is
made for it: the [European port](../mshvsf/PROGRESS.md)'s sources (`sources = mshvsf`) with a `family.h` of its own.

## What is this game's own

- **The set**: every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( mshvsfj )`). Only the first two program files and the key
  are not the European set's.
- **The program is the European one with its code moved**: `tools/portmap.py` places 96.9% of its instructions here, and the work
  RAM is the same, variable for variable (all 778 the matched instructions name). `family.h` lists the 52 places that moved.
- **Norimaro** is on the character screen (`kNorimaroPlays`), so the modes that choose a fighter can choose him.

## The EX sets (`patched/`)

- `mshvsfex` (USA) and `mshvsfej` (Japan), rc7. Both are made from this set, and the interpreter runs what they change.
- EX calls its own code from places inside a translated block, and comes back into the middle of one. The runtime then
  carries that block on to its end before it looks at the time, as `--cpu blocks` does (`M68K::Run`, `runtime/recomp.cpp`);
  without that the two parted by an instruction in 2 frames of 12,000.
- The damage and clock code is EX's own at the places the cheats and training mode hook, and does the same arithmetic there.
- The colours: four sets a fighter, the second two in ROM EX fills (`mvs.10b`); the byte that says which is 0 to 3 (LP and MP,
  LK and MK, HP, HK).
- Apocalypse's fight is tied to his own stage, so no mode chooses him.
- At the start the port says that the instruction at 0006B4 is "not native": EX changes it, and the machine itself tells the
  native video instead (`Machine::TellVideo`).

## The English Restoration (`patched/`)

- `mshvsfru` (USA) and `mshvsfrj` (Japan), rc1: text and pictures, with a little code that lays the text out. Its characters and colours are the game's own.
- Checked 2026-12-04: `--cpu native` and `--cpu blocks` the same over the ladder (40,000 frames, its ending too), versus (12,000) and the co-op and 2 vs 2 movies;
  `--video check` over 12,000; online's rollback.

## The checks (2026-12-03)

- The game's own set: translated and interpreted the same over the ladder (40,000 frames), versus (12,000), co-op (6,200) and
  2 vs 2 (5,200) movies, with nothing left to the interpreter. Every stage is painted to both ends in widescreen.
- Both EX sets: `--cpu native` and `--cpu blocks` the same over those four movies, over fights with Apocalypse, Norimaro and
  Cyber-Akuma, and (USA) over 60,000 frames of made-up play in the console mode; `--video check` found nothing over 12,000.
- Online's rollback gives the same game on all three sets; rewind was checked on EX USA.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the European set's).
