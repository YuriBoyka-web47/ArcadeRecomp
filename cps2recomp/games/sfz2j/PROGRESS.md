# Street Fighter Alpha 2 (Japan): progress

*Street Fighter Zero 2* of 960430 (ROM set `sfz2j`), on the CPS-2 board. Added 2026-12-04, because strygo's English Restoration is made for it.

## What is this game's own

- **The program is the USA one with code and variables moved**: `tools/portmap.py` places 95.3% of its instructions here. `family.h`
  lists the places, three of them found by hand (the round's steps and the stage's choice).
- **Its sources** are Alpha 2's (`sources = sfa2`).
- **21 characters** (a player's +82), not 24: the numbers 15, 16 and 17 (Zangief's and Dhalsim's other forms, Evil Ryu) show no fighter,
  and the game has none of the tests of 15 and 16 (`family::Classic`). The tables by character are 21 rows long, the names under the
  bars among them (`kPanelRow`).
- **A stunned player's step** does not clear the mark of a hit that knocks down, +134 (0214FE; `kStunClearsKnockDown`).
- **Translated code**: the USA entries moved by portmap, then `make explore`: 2,676 entries.
- The PalMod colours are in `sz2j.07b`.

## The English Restoration (`patched/`)

- `sfa2ru`, `sfz2ra`, `sfz2rj`, rc2: one patch, with a region each (three program files and the graphics; the kit's zips have only the
  files it changes, and the rest come from `sfz2j.zip` beside them).
- **It adds the three forms with their USA numbers**: the tables by character are moved (to 092000 to 0A7000) and 24 rows long, and
  routines of its own test 15 and 16, or give a form its first form's row (08C92A). The rewrites take the tables from the instructions
  that name them (`TableNamedAt`, `PatchCalls` in sfa2.h); the old tables are still there, so a check with the first 21 characters
  alone does not see a mistake: `CHARACTERS="15 16 17"`.
- The added forms' animation lists are of whole addresses, not distances (the patch's 08C7C6; model.cpp).
- The colours are moved to 09C8A0 and 0998A0, into a file PalMod does not know: the colour editor and the text files work, PalMod's
  file is not read.

## The checks (2026-12-04)

- Translated code against the interpreter, frame by frame, the stock set and the three restorations: versus (12,000 frames) and the
  ladder (30,000, through the ending and the staff roll), all the same. On the stock set nothing is left to the interpreter there.
- `check-rewrites`: no call differs on the stock set, nor on `sfa2ru` and `sfz2rj` with the three added fighters
  (`CHARACTERS="15 16 17"`); nor on `sfa2`, `sfa2g` and `sfz2al`, which build the same sources.
- `check-rollback`, 6,000 frames: the stock set and `sfa2ru`.
- `--video check` over versus: no line differs on the stock set, `sfa2ru` and `sfz2rj`.
- `check-widescreen` passes, with a `corners.txt` of its own: this game asks for Manual or Auto after the choice of fighter, and with
  the USA movie the check looked at the versus screen.
- Looked at in pictures: the model viewer and tag teams with the three added fighters, the names after a tag, the colour editor with Evil
  Ryu, the launcher's tile and its four sets starting, every side art picture's frame.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the USA set's).
