# The engines: what plays which machine, how fast, and how to add one

For developers. What comes next is in the plan, [ALPHA-4-HANDOFF.md](ALPHA-4-HANDOFF.md), chapters "Every machine in one
launcher", "The main goal: one engine for every game", "Speed plan" and "Size plan".

## Engines that are libraries in our player

One player, `neogeo-launcher/src/ag_core.cpp`, runs them all: window, sound, keys, controllers, F1 menu, saving (F5, F9),
Continue, the picture for the library. An engine is one file in the folder `cores`. The table of machines is
`neogeo-launcher/src/ag_machines.cpp`. Every game runs in a second copy of the launcher, so the library stays open if an
engine fails.

| Machine | Files | Engine, commit | Licence | Its file, in a ZIP |
|---|---|---|---|---|
| NES | `.nes` `.unf` `.unif` | Mesen `db07fcfc` | GPL-3.0 | 1.25 MB |
| Super Nintendo | `.sfc` `.smc` `.swc` `.fig` | bsnes `f9344df7` | GPL-3.0-or-later | 1.00 MB |
| Game Boy, Color, Advance | `.gb` `.sgb` `.gbc` `.cgb` `.gba` `.agb` | mGBA `0756cfb0` | MPL-2.0 | 0.61 MB |
| Mega Drive | `.md` `.gen` `.smd` `.bin` | BlastEm `efdf9c90` | GPL-3.0-or-later | 0.88 MB |
| Master System, Game Gear, SG-1000 | `.sms` `.gg` `.sg` | Gearsystem `113f02eb` | GPL-3.0-or-later | 0.51 MB |
| Neo Geo Pocket, Color | `.ngp` `.ngc` `.ngpc` `.npc` | Beetle NeoPop `a50d5ac2` | GPL-2.0-or-later | 0.17 MB |
| WonderSwan, Color | `.ws` `.wsc` | Beetle WonderSwan `77d26500` | GPL-2.0-or-later | 0.11 MB |
| PC Engine | `.pce` `.sgx` | Beetle PCE `b20b1feb` | GPL-2.0-or-later | 0.61 MB |
| Atari 2600 | `.a26` `.bin` | Stella `ae8b78a0` | GPL-2.0-or-later | 1.99 MB |
| Atari 7800 | `.a78` | ProSystem `8a880142` | GPL-2.0-or-later | 0.05 MB |
| PlayStation | `.cue` `.chd` `.pbp` `.iso` | PCSX ReARMed (`scripts/build_ps1.sh`) | GPL-2.0-or-later | 0.8 MB |

A game is known by what is in its file, or by the ending. Atari 2600 games say nothing about themselves, and many other files
end in `.bin` too: such a file is taken when you add it with "+ Add games", not when it only lies in the games folder. With the
ending `.a26` both ways work.

All games of cartridges also start from a ZIP, `.7z` or `.rar`, one or many. No BIOS is needed for any of these. The engines
are built unchanged, with one exception: the extra sound chip of the Japanese Master System is silent, because the code that
plays it may not be used commercially and our licence allows that to everybody. Master System games have their normal sound;
the few Japanese ones with extra music play without that part.

Neo Geo, Capcom and the separate programs (MAME, Dolphin, RMG, melonDS) are described in [STATUS.md](STATUS.md) and
[PILOT-04A1.md](../scripts/PILOT-04A1.md).

## Test results, 26 December 2026

38 free games and test programs, with the engines as `build_cores.sh` makes them. All 38 start, 34 of them move and the other
4 are still pictures by design. In all 38 a saved game comes back exactly and Continue goes on where the game was closed.
Speed: Intel Core i7-10850H, one after another, nothing else running.

| Machine | Free games | Times as fast as needed, slowest game | Slowest single picture (16.7 ms allowed) | Memory | Pictures it can go back |
|---|---|---|---|---|---|
| NES | 2 | 9.4 | 3.4 ms | 18 MB | 7 |
| Super Nintendo | 10 | 5.7 | 6.2 ms | 155 MB | 0 to 2 |
| Game Boy Color | 2 | 79 | 0.5 ms | 13 MB | 39 |
| Game Boy Advance | 1 | 42 | 1.4 ms | 31 MB | 18 |
| Mega Drive | 2 | 11 | 3.0 ms | 20 MB | 9 |
| Master System | 2 | 55 | 0.6 ms | 13 MB | 52 |
| Game Gear | 2 | 59 | 0.7 ms | 13 MB | 57 |
| SG-1000 | 2 | 63 | 1.9 ms | 13 MB | 60 |
| Neo Geo Pocket Color | 3 | 23 | 2.3 ms | 12 MB | 21 |
| WonderSwan | 2 | 62 | 0.7 ms | 11 MB | 60 |
| WonderSwan Color | 3 | 69 | 0.6 ms | 11 MB | 66 |
| PC Engine | 3 | 31 | 1.2 ms | 14 MB | 29 |
| Atari 2600 | 2 | 18 | 1.7 ms | 17 MB | 16 |
| Atari 7800 | 2 | 63 | 0.5 ms | 11 MB | 60 |

"Pictures it can go back" is for online play: when a key of the other player comes late, the engine goes back to a saved
point and does the pictures again before the next one is due. This is how many it can do.

One game of each of the 16 machines was also played through the launcher's own window: added, found by search, started, played
with keys, saved with F5, loaded with F9, menu with F1, closed, Continue. For the first Game Boy and the first Neo Geo Pocket
those were games that also know the Color model.

**Not tested:** any commercial game on these ten engines, a real controller, sound from speakers (the runs only measure that
sound comes, and how much), two players, a second PC, games with extra chips in the cartridge.

**Do it again:**

```bash
bash scripts/get_free_games.sh "/c/free games"                                  # 38 files, from their own authors
bash scripts/test_cores.sh "/c/ArcadeLauncher" "/c/free games" "/c/results"     # JOBS=1 for the speeds
```

Then look at the pictures in the results folder: a wrong picture still counts as "OK" for the script.

## Build them

```bash
bash scripts/build_cores.sh             # all ten, once, about ten minutes, into neogeo-launcher/cores (not in Git)
bash scripts/build_cores.sh mesen       # only this one again
```

It takes each engine at the commit written in the script, leaves out what is not built, builds it so that it needs nothing
but Windows, and keeps its licences and its source for the package. `pilot_04a1.sh` stops when one is missing.
`arcade-launcher.exe --ag-core engines` loads every engine of the package and names its version.

## How big the package is

`stage_pilot.sh` stops when the ZIP is bigger than `AG_PACKAGE_MB`: 600 MB now, 400 MB before. The 200 MB more are for
four programs of their own and ten more engines of our player:

| Part | In the ZIP | Unpacked |
|---|---|---|
| ScummVM 2026.4.0: adventure games | 119 MB | 201 MB |
| PCSX2 2.8.2: PlayStation 2, without its updater | 40 MB | 113 MB |
| Flycast 2.7: Dreamcast | 9 MB | 21 MB |
| openMSX 22.0: MSX | 8 MB | 19 MB |
| Ten more engines for consoles and DOS, with their sources | 14 MB | 22 MB |

Measured before packing; `stage_pilot.sh` prints the real table. A machine that moves from a program of its own into our
player takes its program out of the package again: that is the way down.

## Add a machine

1. **Licence.** Read the engine's own files. All its parts must fit GPL-3.0, also for commercial use. If not, stop here.
2. **Build.** One line in `scripts/build_cores.sh`: name, address, commit, what is taken, licences.
3. **Table.** One line in `ag_machines.cpp`: names, file, endings, players, buttons. Where the game file itself says what it
   is, teach `by_contents` to see it: file endings are often wrong.
4. **Package.** One line in `scripts/pilot_package_files.txt`, the authors in `scripts/PILOT-NOTICES.txt`, the machine in
   `scripts/PILOT-TESTER.txt`.
5. **Free game.** At least one in `scripts/get_free_games.sh`, from its author's own page, with its SHA-256.
6. **Test.** `test_cores.sh`, then by hand in the launcher from adding it to Continue. Put its line into the table above.
7. **Say what was tested** in [STATUS.md](STATUS.md), and what was not.

What the player cannot do yet, so what makes a machine harder: 3D pictures from the graphics card, a page for the engine's own
settings, a BIOS of the player, games on several discs, a mouse or a pen, a keyboard on the screen, more than two players.
