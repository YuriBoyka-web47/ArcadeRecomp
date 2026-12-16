# Street Fighter II: Champion Edition (Japan 920803): progress

ROM set `sf2cejc`. Added 2026-12-04 (issue #593): [another version of that game](../sf2cej/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is `sf2cejb`'s with its code moved** by a few bytes. `family.h` is [that version's](../sf2cej/PROGRESS.md) list carried through
  `tools/portmap.py`'s map, and its work RAM is the same. The sources are Super Street Fighter II Turbo's (`sources = ssf2t`).
- **The region, the DIP switches and Side art's frames** are that version's too.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-release` (40,000 frames of the ladder), `check-rollback`, `check-online`: ok. The ladder movie plays to the ending, with none of the
  ROM's own instructions left to the interpreter.
- `check-rewrites`: no call differs. `check-widescreen`: every stage painted to both ends (at most 14 columns short, under the 20 allowed).
- Every mode looked at beside the same mode of `sf2cej`.

## Next

- Nobody has played it by hand yet.
