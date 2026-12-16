# Darkstalkers (Japan): progress

*Vampire: The Night Warriors* of 940705 (ROM set `vampj`), on the CPS-2 board. Added 2026-12-04, because strygo's English Restoration is made for it.

## What is this game's own

- **The program is the European one with its code moved**: `tools/portmap.py` places 99.7% of its instructions here, and no variable moved. `family.h` is Darkstalkers' with every ROM place moved.
- **Its sources** are Night Warriors' (`sources = nwarr`), as the European Darkstalkers' are.
- **Translated code**: the European entries moved by portmap, then made-up play: 5,000 entries.
- The PalMod colours are in `vamj.09a`.

## The English Restoration (`patched/`)

- `vamprest`, rc2: text, pictures and a little code. No change is in a place or table the sources name.
- `dstlkex` (USA) and `dstlkexj` (Japan), Darkstalkers EX rc1 (2026-12-05): about 1,466 bytes of code changed, and much else. What
  the port's sources meet in it:
  - All 20 damage writers become `jmp`s into EX's own code. The port's hook runs first, so the cheats still work (the ladder with
    no damage took none, and one hit put each opponent down).
  - The versus stage's code (0059C6) becomes EX's jump; the port's hook steps in only when a mode asks for a stage.
  - The colour table is read through EX's code (f5a60), and 60 colour bytes differ: with EX the custom colours take no PalMod file
    (`IsEx()` in `games/nwarr/src/nwarr.h`), and the hidden characters switch leaves the character screen alone (Huitzil and
    Pyron have cells of their own there).
  - As with the other EX patches, three `video_writes` (000834, 0008A6, 0041F8) are not native there: EX's code, run as it is.

## The checks (2026-12-04; EX 2026-12-05)

- Darkstalkers EX, USA and Japan, and the stock set again: `--cpu native` and `--cpu blocks` the same over the ladder (30,000
  frames, Huitzil and Pyron among the opponents, to the ending), versus (12,000) and made-up two-player play (`--auto 7:400`,
  20,000). The stock set's versus hash is the installed app's.

- The game's own set and the English Restoration: `--cpu native` and `--cpu blocks` the same over the ladder (30,000 frames, through
  an ending and the staff roll) and versus (12,000). Nothing of the game's own set is left to the interpreter.
- `--video check` over versus: 80 lines of one frame (983) are drawn differently, the same ones as in the European Darkstalkers.
- Online's rollback gives the same game on both. `check_widescreen.sh`: every stage is painted to both ends, and with invisible walls
  the memory is the board's. (On the English Restoration the script ends in FAILED: it counts the instructions the interpreter runs, and
  there the changed ones are.)
- Training, survival and the endless battle start and play on the English Restoration in widescreen.

## Next

- Nobody has played it by hand yet. EX's console mode has not been tried.
- Its stages are not guests in the other games (they are the European set's).
