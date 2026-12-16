# Super Street Fighter II Turbo (USA 940223): progress

ROM set `ssf2tur1`. Added 2026-12-05: [another version of that game](../ssf2t/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the Japanese one's in English**: `tools/portmap.py` places 97.6% of its instructions (the rest are the
  words' code), all but one of those at the same address, and no variable moved. `family.h` lists the 101 places the sources name (99 found by
  `tools/places.py`, two by hand: Vega's jump to the wall, the same four instructions at the same addresses).
- **The region**: the World set of 940223 differs from this one only in its header (`online_words` 0000C0-0000DE and 0001CC),
  and is in its Region list. The USA's later revision (`ssf2tu`, 940323) changes code (00B6CA): not taken.
- **The PalMod colours** are in `sfxu.04a`.
- **Side art's frames** are its own: the start is a little longer, so each moment is 10 to 30 frames later; the title is the
  Turbo logo.

## The checks (2026-12-05)

- `check`, `check-blocks` (40,000 frames of the ladder), versus, `check-rollback`, `check-online`, `check-rewrites`, `check-widescreen`: ok, and
  `check-online` with the World set joining.
- Every mode looked at beside the same mode of `ssf2t`.

## Next

- Nobody has played it by hand yet.
