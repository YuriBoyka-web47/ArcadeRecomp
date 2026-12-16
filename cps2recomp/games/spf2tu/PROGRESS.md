# Super Puzzle Fighter II Turbo (USA): progress

ROM set `spf2tu`. Added 2026-12-05: [another version of that game](../puzzle_fighter/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the European one's with code moved**: `tools/portmap.py` places 99.7% of its instructions, a third of them
  moved, and no variable moved. The European sources name their places as `At(0x...)` now (`src/places.h`), and `family.h`
  lists the 351 places (all found; the second set of gem colours by hand, 0xFC0 after the first as in the European program).
- **The graphics** are in the last row of sockets, as the European set's (`@800000`).
- **Its start** has notices of its own ("Recycle it, don't trash it!", a parental advisory) and no VS COM / VS HUMAN screen,
  so Side art's frames are its own: the title and Morrigan about 500 later, the two players' portraits on the versus screen
  (both Ryu, player 2's in his second colours, where the European set's has Hsien-Ko) with their controls 370 later.

## The checks (2026-12-05)

- `check`, `check-blocks` (the ladder), versus, `check-rollback`, `check-online`, `check-rewrites`: ok.
- The European game's versus hash log is the same as before its sources went through `At()`.
- Every mode looked at beside the same mode of `puzzle_fighter`.

## Next

- Nobody has played it by hand yet.
