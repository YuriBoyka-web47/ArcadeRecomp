# Street Fighter Zero 2 Alpha (Japan): progress

ROM set `sfz2alj`. Added 2026-12-04 (issue #593): [another version of that game](../sfz2al/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the Asian one's with code and variables moved**: the variables FF20D8 to FF5482 are 2 lower. The sources are Alpha 2's
  (`sources = sfa2`), and `family.h` lists the places, found from Alpha 2's program and from the Asian one's.
- **A hit that lands** does not clear a player's +256 here (`kReelClearsToo` is 0).
- **It asks for Manual or Auto** after the choice of fighter, as the Japanese Zero 2 does: `corners.txt` is that game's.
- The PalMod colours are in `szaj.07a`.
- The three patches of the Asian version (English Restoration, Gold, EX) are for that one only.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-release` (40,000 frames of the ladder), `check-widescreen`, `check-rollback`, `check-online`: ok. The ladder movie plays to the
  ending with nothing left to the interpreter.
- `check-rewrites`, the hidden and EX characters among them: no call differs.
- Every mode looked at beside the same mode of `sfz2al`, and Side art.

## Next

- Nobody has played it by hand yet.
