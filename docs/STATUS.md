# Status of Arcade Games: what works, what does not, what is next

28 December 2026. This is `yuri/alpha-4` with pull request 4, pull request 5 (the older consoles and the plan) and the one after
it, which adds 16 newer machines, among them PlayStation 2, Dreamcast, Saturn and DOS. This page is for Yuri, for testers, and
for an AI that is given the link. It is meant to be enough to start with; the links at the end have the details.

**Built, but not here yet:** PSP, a controller or keyboard for each player, the launcher used with a controller alone, a lobby,
and online play for more machines. They are on a branch of their own and come as the next pull request. Please do not build them a
second time.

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
| NES, Super Nintendo, Game Boy, Color and Advance, Mega Drive, Master System, Game Gear, SG-1000, Neo Geo Pocket and Color, WonderSwan and Color, PC Engine, Atari 2600 and 7800 | ten small engines, libraries the launcher loads as it does for PlayStation | `scripts/build_cores.sh`, `ag_machines.cpp`, [ENGINES.md](ENGINES.md) |
| **New:** Atari Lynx, Atari Jaguar, ColecoVision, Vectrex, Virtual Boy, Pokémon mini, Game & Watch, Sega CD, Saturn, DOS | ten more of these small engines | the same |
| **New:** Sega 32X, PC Engine CD | the engines of the Mega Drive and the PC Engine | the same |
| **New:** Dreamcast | Flycast 2.7, a program the launcher starts | `scripts/get_engines.sh`, `ag_engines.cpp` |
| **New:** PlayStation 2 | PCSX2 2.8.2, the same way | the same |
| **New:** adventure games | ScummVM 2026.4.0, the same way | the same, and `ag_adventures.cpp` |
| **New:** MSX | openMSX 22.0, the same way | the same |

That makes 42 machines and 31 engines. 21 of the engines are libraries in our own player, two are players of our own (Neo Geo and
Capcom), and eight are separate programs.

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
bash scripts/build_cores.sh    # once: the twenty small engines
bash scripts/get_engines.sh    # once: the eight separate programs, with their checksums checked
bash scripts/pilot_04a1.sh     # builds everything into Pilot-04A1-XXXXXX, about an hour the first time
bash scripts/stage_pilot.sh Pilot-04A1-XXXXXX    # makes and checks the ZIP (commit first)
```

`get_engines.sh` also needs the redistributable folder of Visual Studio, for the C++ runtime files Dolphin and PCSX2 use. It has more
programs than before: delete `neogeo-launcher/engines` once, and run it again.

**Where to read first.** `neogeo-launcher/src/gui.cpp` (the library, adding, Play), `ag_engines.cpp` (other machines),
`ag_discs.cpp` (what a disc is, also inside a packed file), `ag_bios.cpp` (the system files players add), `ag_core.cpp` and
`ag_machines.cpp` (PlayStation, the consoles and DOS), `ag_adventures.cpp` (adventure games), `ag_prepare.h` and `ag_cps_worker.cpp`
(Neo Geo and Capcom), `ag_paths.h` (where everything is kept), `ag_sfx.cpp` (the menu sound). The menu inside the games is
`cps2recomp/recomp-common/menu_page.inc`.

## What works

| What | How far |
|---|---|
| Adding: `.zip`, `.neo`, `.7z`, `.rar`, `.chd`, `.cue`, `.iso`, unpacked folders, a whole folder at once | works |
| **New:** a game is known by what is in its file. A disc says itself which machine it is for. A disc or an arcade set of another board also plays from a ZIP, RAR, 7z or self-unpacking download as it is | works with free games and with a tester's own downloads. A packed disc is unpacked once into the launcher's folder, which needs room for the whole disc and 1 GB more |
| **New:** a download that is cut short or damaged, or has a password | the launcher says so and adds nothing. Programs that come inside a download are never unpacked and never started |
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
| **New:** Atari Lynx, Jaguar, Virtual Boy, Vectrex, Pokémon mini | works: free games start, save, load and go on where they were closed. Jaguar is the heaviest: its slowest free game runs 2.4 times as fast as needed, so a weak PC may be too slow |
| **New:** ColecoVision | works: a free game, with a free replacement for its BIOS |
| **New:** Saturn | works with two free games, as `.cue` and as `.chd` |
| **New:** DOS: SkyRoads, Jetpack, Kazugrid | works: straight from their ZIP, with the PC's own keys. F12 is the menu there |
| **New:** Dreamcast: Volgarr the Viking, 240p Test Suite | works: started, saved, loaded, closed, Continue |
| **New:** PlayStation 2: Xump, Fruit'Y | works with the player's own BIOS: started, saved, loaded, closed, Continue. A tester's own game on a DVD started too |
| **New:** adventure games: Beneath a Steel Sky, Drascula, Flight of the Amazon Queen, Lure of the Temptress | works, from a folder or a ZIP. Continue goes on where ScummVM saved last, which it does once a minute |
| **New:** MSX, five free games | works: saved, loaded, closed, Continue |
| **New:** a soft click in the launcher's menus, and a switch for it: Settings, Audio, "Menu sounds" | works, and the choice is kept. Whether the launcher should have a sound at all is a question for Yuri, below |
| Speed of the engines of the 16 older consoles on this PC (Intel Core i7-10850H) | 5.7 times as fast as needed or more, measured one after another |
| Online: Cadillacs for 2, 3 and 4; Final Fight, The Punisher, Street Fighter Alpha, Alpha 3 and Neo Geo for 2 | works through the real match service, but every launcher was on one PC |
| Wide screen in Neo Geo games | works |
| The whole package with the older consoles, a ZIP of 391 MB | made here; its own checks pass, and 131 of 131 cases of its play test with two Capcom games |
| The whole package with the newer machines, a ZIP of 582 MB | made here from commit `922e736`, so without the last two steps (games known by their contents, and the menu sound); its own checks pass, among them that every engine in it starts or is whole |
| One look on every page, and one menu in Capcom, Neo Geo and PlayStation games, on the consoles and in DOS games | works |

The single results are in [TEST-ADD-AND-PLAY.md](TEST-ADD-AND-PLAY.md), those of the consoles in [ENGINES.md](ENGINES.md).

## Not tested

- **Online between two homes.** This is the most important missing test.
- Real controllers, in any game.
- Sound from the speakers. The automatic runs have no sound.
- A second PC with this version.
- 58 of the 63 Capcom games. They load, but we have no copy to play. Marvel vs. Capcom is one of them.
- A Wii game, and a disc of a real GameCube or PlayStation game.
- Games for the 32X, PC Engine CD and Game & Watch. The first two need the player's own system files, and we have none; for
  Game & Watch we found no free game.
- Sega CD: our free test disc stays on its loading screen. No other game was tried.
- A Dreamcast game as `.gdi` or `.chd`, two players on Dreamcast and PlayStation 2, adventure games on several CDs.
- Full screen in the separate programs. Only PlayStation 2 was tried.
- A commercial game on any of the older or newer consoles: we used free ones only, but for one PlayStation 2 disc of a tester's
  own. Games with extra chips in the cartridge may behave differently. Two players there, and a game made only for the first Game
  Boy or the first Neo Geo Pocket.

## Not done

- Only Capcom and Neo Geo games can host or join a match in this version.
- The eight separate programs (MAME, Dolphin, RMG, melonDS, Flycast, PCSX2, ScummVM, openMSX) have menus of their own, not ours.
- Choosing which controller or keyboard belongs to which player, more online play, and PSP: built, on the branch that comes next.
- Commodore 64, Amiga, Sega Model 3, more arcade boards. The whole list, with how hard each one is:
  [the plan](ALPHA-4-HANDOFF.md#every-machine-in-one-launcher).
- One engine for every game. **This is now the main goal.** 21 of the 31 engines already run in one player. The steps:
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
- Flycast 2.7 stood still after loading a saved game when it draws on a thread of its own. The launcher switches that off.
- ScummVM 2026.4.0 can end with a Windows error after it has answered what a folder holds. The answer is right, and the
  launcher takes it.
- The package is big: 582 MB as a ZIP, 1.4 GB unpacked. The plan says how it gets smaller.

## The plan

The steps are those of [ALPHA-4-HANDOFF.md](ALPHA-4-HANDOFF.md), revision 1.9.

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
| 08: one menu in the games | done for Capcom, Neo Geo, PlayStation and all that runs in our own player |
| 09, 10: one download, then publishing | not started; needs Yuri's approval |
| M1: older consoles in our own player | done, with twelve more machines since then (Lynx to DOS); waits for Yuri's review |
| M2 to M8: one engine for every game | not started as steps. Dreamcast, PlayStation 2, adventure games and MSX are there before their step, still as programs of their own |
| S1 to S7: speed | the first measurement is done |
| Z1 to Z6: size | measured. The packaging has a table of sizes and a limit, now 600 MB (400 before the newer machines); the steps are not started |

## What Yuri can do next

1. Unpack the ZIP and play two or three games, with a controller and with speakers.
2. Play one online match with Ans, from two homes. Note the game, how long it ran, and whether both saw the same.
3. Review pull request 4, then pull request 5 with the older consoles and the new plan, then this one. The part for other
   machines can be reviewed or left out by itself.
4. Decide:
   - Does online stay in this pilot? The plan said "No multiplayer claim for this pilot".
   - Is the match service of cps2recomp's author fine for the tests, or should there be a service of our own?
   - Do the games of other machines belong in Alpha 4, or in a version after it?
   - PSP is "on hold" in the plan. Ans wanted it, and it is built, on the branch that comes next. Does it stay in this version?
   - The launcher's menus make a soft click now, with a switch to turn it off. Ans is not sure about it: keep it, keep it but
     switched off at first, or take it out?
   - Is "one engine for every game" the right main goal, and are its steps in the right order?
   - What is the weakest PC the games should run on?

## Rules for whoever works on this

- Work on Version 3, branch `yuri/alpha-4`. Leave Version 2, `main` and the Alpha 3 tags alone.
- Never commit games, BIOS files, code made from a game, packages, personal settings or logs.
- Do not say that a game or a mode works before it was run. Write down what was not tested.
- Keep the jade and red design and the AG logo.

More: [plan and handoff](ALPHA-4-HANDOFF.md) · [engines](ENGINES.md) · [testing guide](TESTING-GUIDE.md) · [test results](TEST-ADD-AND-PLAY.md) ·
[building](../scripts/PILOT-04A1.md)
