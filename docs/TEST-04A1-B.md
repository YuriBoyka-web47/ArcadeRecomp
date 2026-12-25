# 04A.1-B test results: repeat play and test package

25 December 2026. Cadillacs and Dinosaurs, World 930201, complete parent ZIP (16 of 16 parts), offline only.
Tested: `ArcadeLauncher-04A1-test-0da2cac.zip`, made by `scripts/stage_pilot.sh` and unpacked as a tester would.

| Commit | Windows | Game/revision | Mode | First play | Restart | Clean PC |
|---|---|---|---|---|---|---|
| 0da2cac | 11 Pro, build 26300 (26H2) | dino, World 930201 | offline, interpreter | pass | pass, twice | **not tested** |

| Input/audio | Save/load | Result | Failure steps | Redacted log excerpt |
|---|---|---|---|---|
| keyboard pass; sound produced: pass; speakers and controller **not tested** | pass | 48 of 48 automatic checks pass | none open | `Arcade Games: interpreter module loaded (dino v1)` |

## What was checked

| Step | Case | Result |
|---|---|---|
| 01 | Module loads; 600 interpreter frames (`check.log`, `smoke.log`) | pass |
| 02 | One import, one Ready entry, no game program asked for or found | pass |
| 02 | Play opens the game; coin, start, choose a fighter, fight in stage 1 with the keyboard | pass |
| 02 | F1 stops the game; F1 again and Resume go on | pass |
| 02 | Save (F5), play on, load (F9): the picture is the saved one again, pixel for pixel | pass |
| 02 | Leave by closing the window, and by F1, Quit, Enter: exit code 0, library back | pass |
| 02 | Same EXE opened twice more: Play works at once, no second import | pass |
| 02 | History, favorite and a changed setting are kept | pass |
| 02 | Only `arcade-launcher.exe` ran (library and game): no compiler, shell or game EXE | pass |
| 02 | Without Vulkan, the game's fallback shows the picture and the menu | pass |
| 03 | No ZIP; one part missing; one part different; damaged; not a ZIP; module missing: never Ready, no crash | pass |
| 03 | The same three bad ZIPs given to the worker directly: refused, exit code 3 | pass |
| 03 | Right ZIP put back with the launcher open; module put back and restarted: Ready | pass |
| 03 | Two copies, or a broken copy beside a good one: one Ready entry | pass |
| 03 | Folders with spaces in the path (all cases above) | pass |
| 04 | Package from an explicit list, with notices and source; runs with only Windows on PATH | pass |
| 04 | Another Windows x64 PC without developer tools | **not tested** |

## Not tested yet

- A clean second PC. Having only Windows on PATH is close to it, but it is not the same.
- Sound from the speakers. The game's sound was written to a file and measured.
- A controller.
- By eye: the normal Vulkan picture and full screen.
- The **+ Add games** file window itself. The import behind it was used, as when a ZIP is dropped on the launcher.
- A whole stage from start to end. The tests play the beginning of stage 1.
- sdl2-compat. This PC has the original SDL2 2.32.10, so the launcher did not need the SDL3 beside it.

One early run of the test script took about 90 seconds longer than it should have between the game's end and the next
step. The four full runs after it did not, and the library now has to answer within 3 seconds to pass. If a tester sees
the library hang after a game, please report it.

## To repeat it

See "04A.1-B" in `scripts/PILOT-04A1.md`. On the second PC: unpack the ZIP and follow `READ ME FIRST.txt`.
