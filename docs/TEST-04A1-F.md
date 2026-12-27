# 04A.1-F test results: automatic preparation

25 December 2026. Cadillacs and Dinosaurs, World 930201, and Final Fight, World, set 1, complete parent ZIPs, offline
only. Tested: `ArcadeLauncher-04A1-test-6512a6a.zip`, made by `scripts/stage_pilot.sh` and unpacked as a tester would.
Windows 11 Pro, build 26300 (26H2). How it works: "04A.1-F" in `scripts/PILOT-04A1.md`.

## What was checked, for each game

| Case | Result |
|---|---|
| First start: checked in the background, then Ready; the runtime is loaded once | pass |
| What was found is saved | pass |
| Restart: Ready from the saved index, the runtime is not loaded again | pass |
| Damaged index: everything is checked again | pass |
| Damaged runtime module: not Ready, and no Windows message; put right: Ready again | pass |
| Add folder with two more copies of the game: one entry | pass |
| ZIP written over while the launcher is open: not Ready; put right: Ready | pass |
| Play pressed during the first check: the game starts by itself after it | pass |
| ZIP damaged inside, with the same size, date and list of parts: refused at the start (exit code 3), then not Ready | pass |

The whole play test: 127 of 127 pass (play 68, bad inputs 28, both games together 11, preparation 20).

`scripts/test_prepare.cpp` checks with made-up files what cannot be done with a real game: another catalog entry or
revision, another DLL beside the module, another launcher, a file with the same size and date but another part in it, an
index of another version or cut off, and closing in the middle. `test_cps_pilot.sh`, `test_pilot_packaging.sh`,
`test_pilot_stage.sh` and `test_discovery.cpp` pass (the link test of `test_discovery` is skipped on Windows). The
changed files also compile without `AG_CPS_PILOT`.

A renamed ZIP that keeps its favorite was looked at by eye for Cadillacs.

## Not tested yet

- A clean second PC.
- The **+ Add games** and **Add folder** file windows themselves (the test hands over the same paths).
- A very large library, a network drive and a USB drive that is taken out.

## Not part of this change

Neo Geo games are identified in the background and translated when they are first played, as before.
