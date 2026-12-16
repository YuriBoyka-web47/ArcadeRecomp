# X-Men vs. Street Fighter (Japan 960910): progress

ROM set `xmvsfjr3`. Added 2026-12-04 (issue #593): [another version of that game](../xmvsf/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the European one's with its code moved**, and the same work RAM. `family.h` lists the places; four were found by hand: three
  of the walls' seventeen alike tests (by their order) and the push's table (08AEEE, by the instruction that names it).

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-release` (40,000 frames of the ladder), `check-widescreen`, `check-rollback`, `check-online`: ok.
- Every mode looked at beside the same mode of `xmvsf`, and Side art.

## Next

- Nobody has played it by hand yet.
