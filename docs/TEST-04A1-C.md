# 04A.1-C test results: Final Fight, and Cadillacs again

25 December 2026. Final Fight, World, set 1 (12 of 12 parts) and Cadillacs and Dinosaurs, World 930201 (16 of 16
parts), complete parent ZIPs, offline only. Tested: `ArcadeLauncher-04A1-test-4222117.zip`, made by
`scripts/stage_pilot.sh` and unpacked as a tester would.

| Commit | Windows | Game/revision | Mode | First play | Restart | Clean PC |
|---|---|---|---|---|---|---|
| 4222117 | 11 Pro, build 26300 (26H2) | ffight, World, set 1 | offline, interpreter | pass | pass, twice | **not tested** |
| 4222117 | 11 Pro, build 26300 (26H2) | dino, World 930201 | offline, interpreter | pass | pass, twice | **not tested** |

| Game | Input/audio | Save/load | Result | Failure steps | Redacted log excerpt |
|---|---|---|---|---|---|
| ffight | keyboard pass; sound produced: pass; speakers and controller **not tested** | pass | 48 of 48 pass | none open | `Arcade Games: interpreter module loaded (ffight v1)` |
| dino | the same | pass | 48 of 48 pass | none open | `Arcade Games: interpreter module loaded (dino v1)` |
| both together | - | - | 11 of 11 pass | none open | - |

## What was checked

For each game, the same cases as in `TEST-04A1-B.md`: import once, Play, keyboard, F1, Resume, save and load, leaving
the game, two restarts, history, favorite and setting; and the bad inputs (no ZIP, incomplete, wrong part, damaged, not
a ZIP, module missing, duplicates, paths with spaces). The play test now also wants the picture to be far from the
title screen, so a game that waits at its title does not pass.

With both games:

| Case | Result |
|---|---|
| Both complete: two Ready entries, each opens its own game, one after the other | pass |
| Final Fight incomplete: Cadillacs stays Ready | pass |
| The module of one game missing: only that game is not Ready (both ways) | pass |
| Final Fight in a file named `dino.zip`: Final Fight is Ready, Cadillacs is not | pass |
| Worker started with the other game's ZIP: refused, exit code 3 (both ways) | pass |
| Worker started with a game that is not on the list: refused, exit code 2 | pass |
| Only `arcade-launcher.exe` runs: no game EXE, compiler or shell | pass |

Scripts: `test_cps_pilot.sh`, `test_pilot_packaging.sh`, `test_pilot_stage.sh` and `test_discovery.cpp` pass (MSYS2 on
Windows; the link test of `test_discovery` is skipped there). The changed files also compile without `AG_CPS_PILOT`.

## Not tested yet

- A clean second PC. These tests ran on a developer PC that has Git and MSYS2.
- Sound from the speakers, a controller, full screen, and the normal Vulkan picture by eye.
- The **+ Add games** file window itself.
- A whole stage from start to end. The tests play the beginning of stage 1.
- `ffightj` and other revisions: not on the list, so not offered.
- A full ordinary build (without the pilot). Only the changed files were compiled that way.

## To repeat it

See "04A.1-B" and "04A.1-C" in `scripts/PILOT-04A1.md`.
