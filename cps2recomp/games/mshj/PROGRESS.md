# Marvel Super Heroes (Japan): progress

The last Japanese release, of 1995-11-17 (ROM set `mshj`), on the CPS-2 board. Added 2026-12-04, because strygo's EX patch is made
for it: the [European port](../msh/PROGRESS.md)'s sources (`sources = msh`) with a `family.h` of its own, as
[X-Men vs. Street Fighter's](../xmvsfj/PROGRESS.md) is.

## What is this game's own

- **The set**: the first three program files and the key are not the European set's; the key is `mshjr1`'s.
- **The program is the European one with its code moved**: `tools/portmap.py` places 99.3% of its instructions here. `family.h`
  lists the 42 places the sources name, most of them 8 bytes on.
- **The work RAM**: the variables from FF27D2 to FF2C42 are 4 bytes lower here (a few of the first by 3, one by 1 the other way).
  The sources name none of those; the ones they name are where they were.
- **Translated code**: the European entries moved by portmap, then `make explore`: 1,274 entries.

## The EX sets (`patched/`)

- `mshexu` (USA) and `mshexj` (Japan), rc2. Both are made from this set, and the interpreter runs what they change.
- **Anita** is character 0x18 (the number after Thanos's; `Characters()` in `msh.h` is 13 with EX), whom the modes, the model viewer
  and the colour editor have too.
- **The colours**: EX reads them from copies of its own: a table at 13F900, four sets a character, 0x60 bytes apart, by the byte
  `kColourChoice` (0 a light or medium punch, 1 a kick, 2 the heavy punch, 3 the heavy kick). A PalMod-changed `msh.05a` changes the
  board's, which EX does not read, so only the text files are taken with EX.
- Console mode is set in the test menu's EX page.
- At the start the port says that the instructions at 00067A, 000682 and 0008D6 are "not native": EX changes them, and the machine
  itself tells the native video instead (`Machine::TellVideo`).

## The English Restoration (`patched/`)

- `mshrest` (USA), rc1: text and pictures, with a little code that lays the text out. Its characters and colours are the game's own.
- Checked 2026-12-04: `--cpu native` and `--cpu blocks` the same over the ladder (40,000 frames, its ending too), versus (12,000);
  `--video check` over 12,000; online's rollback.

## The checks (2026-12-04)

- The game's own set: translated and interpreted the same over the ladder (40,000 frames) and versus (12,000) movies, with nothing
  left to the interpreter. Every stage is painted to both ends in widescreen.
- Both EX sets: `--cpu native` and `--cpu blocks` the same over those movies (30,000 frames of the ladder), over fights with Anita,
  Thanos and Dr. Doom, 45,000 frames of made-up play in the console mode, and an endless battle (15,000).
- `--video check` over 9,000 frames of EX USA, a fight of Anita's and Thanos's.
- Online's rollback gives the same game on all three sets; rewind was checked on EX USA.

## Next

- **Hidden characters**: Start itself takes the character in this game, so holding Start first gives Dr. Doom; Thanos comes only with
  a kick in the same frame as Start. The European port does the same.
- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the European set's).
