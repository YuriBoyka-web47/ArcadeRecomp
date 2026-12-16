# Street Fighter Zero 3 (Japan 980727): progress

ROM set `sfz3jr1`. Added 2026-12-04 (issue #593): [another version of that game](../sfa3/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the last revision's (980904) with its code moved**, and the same work RAM. `family.h` lists the places; three were found by
  hand: the animations' table's instruction (02C048), the throw's test (02E22C: here it does not keep +32F) and the effects' colours (3329EC).
- The PalMod colours are in `sz3.09a`.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-release` (40,000 frames of the ladder), `check-rewrites`, `check-widescreen`, `check-rollback`, `check-online`: ok. The ladder movie plays
  to the ending with nothing left to the interpreter.
- Every mode looked at beside the same mode of `sfa3`, and Side art.

## Next

- Nobody has played it by hand yet.
