# Cyberbots (Japan): progress

*Cyberbots: Fullmetal Madness*, Japan 950420 (ROM set `cybotsj`), on the CPS-2 board. Added 2026-12-04, because strygo's English
Restoration is made for it.

## What is this game's own

- **The program is the European one with code and tables moved** by a few bytes: `tools/portmap.py` places 96.3% of its instructions
  here, and no variable the sources name moved. `family.h` lists the places, one of them by hand (the end of the colour tables).
- **Its sources** are the European set's (`sources = cybots`), which name their places as `At(0x...)` since this game came.
- **The story**: every scene in Japanese, and a chapter title on the versus screen, which the European release does not show.
- **Translated code**: the European entries moved by portmap, then `make explore` and the ladder's own: 10,414 entries.
- The PalMod colours are in `cybj.04`. The tables are the European set's, byte for byte.

## The English Restoration (`patched/`)

- `cybotsru`, rc1: three program files and the graphics. It changes code at 25 places and puts its text in free space from 3EF300 on; no
  table the sources read is moved.

- `cybotsex` (USA) and `cybotsexj` (Japan), Cyberbots EX rc1 (2026-12-07): a CPS+ set (`board = cpsplus`), with EX's own code in a
  second program ROM at A00000, 64 MB of graphics and a third sample ROM. About 540 instructions of the game's own program are changed,
  most of them into `jsr`s to that code. What the port's sources meet in it:
  - All nine damage writers keep their `sub.w`; the knockout's `move.w #$FFFF` after each becomes EX's `jsr`. The port's hooks are on the
    `sub.w`s, so the cheats still work (one hit put each opponent down, no damage took none, over the ladder).
  - The computer's start (02046C, hooked) keeps its first two instructions; the script table's lookup after them is EX's.
  - The player made from its choices (002188, hooked) keeps its first two moves; the arms' copy after them is EX's. The hidden characters
    switch is off with EX (`IsEx()` in `games/cybots/src/cybots.h`): EX has the hidden machines on its SPECIAL plate.
  - The board's start (00901A) clears free play in EX's code, which sets it again in its console mode (FF7F00): the port's free play
    still works.
  - The colour tables are not changed.

## The checks (2026-12-04; EX 2026-12-07)

- Cyberbots EX, USA and Japan, and the stock set again: `--cpu native` and `--cpu blocks` the same over the ladder (40,000 frames, Mary's
  story to its ending and the staff roll on EX), versus (12,000) and made-up play (`--auto`, one and two players, seven seeds, 20,000-30,000
  frames each; Zero Akuma, Super-8 and Gaits among the machines). `check-widescreen` on both: no unpainted column on any stage, the walls'
  ladder the board's (it ends in FAILED only for the interpreted instructions). `check-rollback`, 6,000 frames, both.

- Translated code against the interpreter, frame by frame, the stock set and the restoration: versus (12,000 frames) and the ladder
  (40,000, the whole story to the staff roll), all the same. On the stock set nothing is left to the interpreter there.
- The European set, whose sources changed (`At()`): the same over the ladder (40,000), and `check-widescreen`.
- `check-rollback`, 6,000 frames: the stock set and the restoration.
- `check-widescreen` passes. On the restoration it ends in FAILED only because it counts interpreted instructions, which a patched set
  always has.
- Looked at in pictures: the story, the model viewer and the colour editor with four machines on each set, the launcher's tile and its
  sets starting, the side art's frames.

## Next

- Nobody has played it by hand yet. EX's console mode has not been tried.
- Its stages are not guests in the other games (they are the European set's).
