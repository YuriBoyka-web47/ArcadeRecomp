# Status of Arcade Games: what works, what does not, what is next

26 December 2026, branch `yuri/alpha-4` with pull request 4 and the one after it, which adds the older consoles. This page
is for Yuri, for testers, and for an AI that is given the link. It is meant to be enough to start with; the links at the end
have the details.

Three words are used strictly here:

- **works**: we ran it and saw it work, on one Windows 11 PC
- **not tested**: it is built, but nobody has run that case
- **not done**: it does not exist yet

## What this is

One Windows launcher for old games. The player adds their own game files and presses Play. No game and no BIOS is in this
repository or in the package. What plays the games is all in the package: the player downloads nothing.

| Games | Played by | Where that is |
|---|---|---|
| Neo Geo, Neo Geo CD | our build of Neo Geo Launcher. Each game is prepared once on the player's PC | `neogeo-launcher/` |
| Capcom CPS-1 and CPS-2, 63 games | our build of cps2recomp, one ready part for each game | `cps2recomp/`, `scripts/pilot_titles.txt` |
| PlayStation | PCSX ReARMed, a library the launcher loads | `scripts/build_ps1.sh`, `ag_core.cpp` |
| Other arcade games | MAME 0.289, a program the launcher starts | `scripts/get_engines.sh`, `ag_engines.cpp` |
| Wii, GameCube | Dolphin 2612, the same way | the same |
| Nintendo 64 | RMG 0.9.1, the same way | the same |
| Nintendo DS | melonDS 1.1, the same way | the same |
| **New:** NES, Super Nintendo, Game Boy, Color and Advance, Mega Drive, Master System, Game Gear, SG-1000, Neo Geo Pocket and Color, WonderSwan and Color, PC Engine, Atari 2600 and 7800 | ten small engines, libraries the launcher loads as it does for PlayStation | `scripts/build_cores.sh`, `ag_machines.cpp`, [ENGINES.md](ENGINES.md) |

That makes 26 machines and 17 engines.

## Guide

**To play.** The playable package is a ZIP that is not on GitHub; Ans sends it to testers. Unpack it into a new folder, open
`arcade-launcher.exe`, press "+ Add games", choose files or press "Add the whole folder", then double-click a game. The keys
are in `READ ME FIRST.txt`.

**To test.** [TESTING-GUIDE.md](TESTING-GUIDE.md) lists free games and where to get them, and what to check.

**To build.** Windows with MSYS2 UCRT64, a checkout in a folder that ends in `version 3/Source`, on the branch
`yuri/alpha-4`. The tools are in [ALPHA-4-HANDOFF.md](ALPHA-4-HANDOFF.md) and [PILOT-04A1.md](../scripts/PILOT-04A1.md).

```bash
bash scripts/build_tcc.sh      # once: what prepares Neo Geo games
bash scripts/build_ps1.sh      # once: the PlayStation part
bash scripts/build_cores.sh    # once: the engines of the older consoles, about ten minutes
bash scripts/get_engines.sh    # once: MAME, Dolphin, RMG and melonDS, with their checksums checked
bash scripts/pilot_04a1.sh     # builds everything into Pilot-04A1-XXXXXX, about an hour the first time
bash scripts/stage_pilot.sh Pilot-04A1-XXXXXX    # makes and checks the ZIP (commit first)
```

`get_engines.sh` also needs the redistributable folder of Visual Studio, for the C++ runtime files Dolphin uses.

**Where to read first.** `neogeo-launcher/src/gui.cpp` (the library, adding, Play), `ag_engines.cpp` (other machines),
`ag_core.cpp` and `ag_machines.cpp` (PlayStation and the older consoles), `ag_prepare.h` and `ag_cps_worker.cpp` (Neo Geo and Capcom), `ag_paths.h` (where everything is kept). The menu inside the games
is `cps2recomp/recomp-common/menu_page.inc`.

## What works

| What | How far |
|---|---|
| Adding: `.zip`, `.neo`, `.7z`, `.rar`, `.chd`, `.cue`, `.iso`, unpacked folders, a whole folder at once | works |
| Added games are kept after a restart | works |
| 5 Capcom games: Cadillacs and Dinosaurs, Final Fight, The Punisher, Street Fighter Alpha, Alpha 3 (USA) | works, played |
| 9 Neo Geo games, among them The King of Fighters '97 and seven free ones | works, played |
| Saving (F5, F9) and Continue in Capcom, Neo Geo and PlayStation games | works |
| MAME: Penguin Brothers, Gridlee | works: added, started, closed. MAME cannot save Penguin Brothers |
| PlayStation: Tetrade | works, 60 pictures a second |
| GameCube: Trogdor: Reburninated, SuDokuL | works: their title screens |
| Nintendo 64: Super Mario 64, Mario Kart 64, Super Smash Bros. | works: added from their ZIP, started, Start pressed, saved with F5. No race or fight was played through |
| Nintendo DS: Sonic Classic Collection | works: added from its ZIP, menus used with keys. The pen (mouse) was not tried |
| The 16 older consoles, with 38 free games and test programs | works: all start, save, load and go on where they were closed. One game of each console was also played through the launcher's window |
| Speed of their engines on this PC (Intel Core i7-10850H) | 5.7 times as fast as needed or more, measured one after another |
| Online: Cadillacs for 2, 3 and 4; Final Fight, The Punisher, Street Fighter Alpha, Alpha 3 and Neo Geo for 2 | works through the real match service, but every launcher was on one PC |
| Wide screen in Neo Geo games | works |
| The whole package, a ZIP of 391 MB | made here; its own checks pass, and 131 of 131 cases of its play test with two Capcom games |
| One look on every page, and one menu in Capcom, Neo Geo, PlayStation and older console games | works |

The single results are in [TEST-ADD-AND-PLAY.md](TEST-ADD-AND-PLAY.md), those of the older consoles in [ENGINES.md](ENGINES.md).

## Not tested

- **Online between two homes.** This is the most important missing test.
- Real controllers, in any game.
- Sound from the speakers. The automatic runs have no sound.
- A second PC with this version.
- 58 of the 63 Capcom games. They load, but we have no copy to play. Marvel vs. Capcom is one of them.
- A Wii game, and a disc of a real GameCube or PlayStation game.
- Full screen in MAME, Dolphin, RMG and melonDS.
- A commercial game on any of the 16 older consoles: we used free ones only. Games with extra chips in the cartridge may
  behave differently. Two players there, and a game made only for the first Game Boy or the first Neo Geo Pocket.

## Not done

- MAME, Dolphin, Nintendo 64, Nintendo DS, PlayStation and older console games cannot host or join a match.
- MAME, Dolphin, RMG and melonDS have menus of their own, not ours.
- Choosing which controller or keyboard belongs to which player. Being worked on, with online play for Penguin Brothers.
- PC Engine games on CD, Sega CD, 32X, PSP, Dreamcast and more. PSP is being worked on. The whole list, with how hard each
  one is: [the plan](ALPHA-4-HANDOFF.md#every-machine-in-one-launcher).
- One engine for every game. **This is now the main goal.** 11 of the 17 engines already run in one player. The steps:
  [the plan](ALPHA-4-HANDOFF.md#the-main-goal-one-engine-for-every-game).
- A release for the public.

## Known problems

- NeoBaja shows the cover of Neo Drift Out.
- A recorded online match of The King of Fighters '97 does not play back the same offline. Both players do see the same game.
- Warrior Man needs its `.neo` file; the file for flash cartridges does not play.
- MAME shows a short notice at the first start of some games and waits for a key.
- MAME plays only sets as version 0.289 names them. It says which file is missing.
- MAME draws with Direct3D 9. Where Windows does not offer it (some remote or virtual screens) the game closes at once, and
  the launcher says that it did not start.
- The extra music of a few Japanese Master System games is silent. The rest of their sound plays.
- The package is big: 391 MB as a ZIP, 1 GB unpacked. The plan says how it gets to about 140 MB.

## The plan

The steps are those of [ALPHA-4-HANDOFF.md](ALPHA-4-HANDOFF.md), revision 1.7.

| Step | State |
|---|---|
| 04A.1-A to C: play from a ZIP, second PC, Final Fight | done; the second PC waits for this version |
| 04A.1-D: Marvel vs. Capcom | its part is in the package, never played |
| 04A.1-E: Street Fighter Alpha 3 | the USA version works; other versions not tested |
| 04A.1-F, G: automatic preparation, clear states | done, waits for Yuri's review |
| 04A.1-H: online | done on one PC, waits for Yuri's review and for step 07 |
| 04B, 05: storage and identity | not started |
| 06: Profile, Friends, Rooms | mostly done |
| 07: online tests with two PCs on two networks | not started |
| 08: one menu in the games | done for Capcom, Neo Geo, PlayStation and the older consoles |
| 09, 10: one download, then publishing | not started; needs Yuri's approval |
| M1: older consoles in our own player | done, waits for Yuri's review |
| M2 to M8: one engine for every game | not started. PSP, a part of M3, is being worked on |
| S1 to S7: speed | the first measurement is done |
| Z1 to Z6: size | measured. The packaging has a table of sizes and a limit; the steps are not started |

## What Yuri can do next

1. Unpack the ZIP and play two or three games, with a controller and with speakers.
2. Play one online match with Ans, from two homes. Note the game, how long it ran, and whether both saw the same.
3. Review pull request 4, then the one with the older consoles and the new plan. The part for other machines can be
   reviewed or left out by itself.
4. Let your AI make the launcher better to use with a controller alone, wherever that is possible. The plan says what is
   meant and how to test it: "06 / Refine the launcher pages", Controller navigation.
5. Decide:
   - Does online stay in this pilot? The plan said "No multiplayer claim for this pilot".
   - Is the match service of cps2recomp's author fine for the tests, or should there be a service of our own?
   - Do the games of other machines belong in Alpha 4, or in a version after it?
   - PSP is "on hold" in the plan. Ans would like it in. May it go on?
   - Is "one engine for every game" the right main goal, and are its steps in the right order?
   - What is the weakest PC the games should run on?

## Rules for whoever works on this

- Work on Version 3, branch `yuri/alpha-4`. Leave Version 2, `main` and the Alpha 3 tags alone.
- Never commit games, BIOS files, code made from a game, packages, personal settings or logs.
- Do not say that a game or a mode works before it was run. Write down what was not tested.
- Keep the jade and red design and the AG logo.

More: [plan and handoff](ALPHA-4-HANDOFF.md) · [engines](ENGINES.md) · [testing guide](TESTING-GUIDE.md) · [test results](TEST-ADD-AND-PLAY.md) ·
[building](../scripts/PILOT-04A1.md)
