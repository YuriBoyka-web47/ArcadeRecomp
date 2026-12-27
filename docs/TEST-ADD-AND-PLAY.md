# Add a game and play: test results

25 to 27 December 2026, Windows 11 Pro, build 26300. All runs hidden, on one PC. Where to get the free games: TESTING-GUIDE.md. "Played" means coin, start and play with keys.

| Game | File | Added with | Played | Saves | Online |
|---|---|---|---|---|---|
| Cadillacs and Dinosaurs (World 930201) | dino.zip | folder | pass | not tested alone | 2, 3 and 4 players: pass |
| Final Fight (World, set 1) | ffight.zip | folder | pass | not tested alone | 2: pass |
| The Punisher (USA 930422) | punisheru.zip | + Add games | pass | 8 of 8 | 2: pass |
| Street Fighter Alpha | sfa.zip | folder | pass | not tested alone | 2: pass |
| Street Fighter Alpha 3 (USA) | sfa3u.zip | + Add games | pass | 8 of 8 | 2: pass |
| The King of Fighters '97 | kof97.zip | folder | pass | exact restore: pass | 2: pass |
| The King of Fighters '97 Plus | kof97pls.zip, no neogeo.zip | folder | pass | not tested alone | 2: pass |
| E-SRG 2.0.0 (free, GPL-3.0) | plain ZIP, and a ZIP in a ZIP | + Add games | pass after a fix | 8 of 8 | 2: pass |
| NeoBaja (free, its maker's GitHub) | neodrift.zip | + Add games | pass | exact restore: pass | 2: pass (without the launchers) |
| Warrior Man (free, its maker's page) | Warrior Man.neo | + Add games | pass after a fix | exact restore: pass | 2: pass (without the launchers) |
| 1ST Defence (free, its maker's page) | 1stdef.7z as downloaded, and 1stdef-mame.zip | + Add games | pass | exact restore: pass | 2: pass (without the launchers) |
| Seraph Zero (free, its maker's page) | the ZIP as downloaded | + Add games | pass | not tested | 2: pass (without the launchers) |
| Bubble Open, demo (free, its maker's page) | the ZIP as downloaded | + Add games | pass | not tested | 2: pass (without the launchers) |
| Blue And Red (free, its maker's page) | the ZIP as downloaded, .chd, .cue | + Add games | pass after fixes | not tested | 2: pass (without the launchers) |

Games of other machines (26 December, launcher built from this change):

| Game | Machine, played by | File | Result |
|---|---|---|---|
| Penguin Brothers (2000) | arcade, MAME 0.289 | penbros.zip, a player's own copy | added, played, its picture kept. MAME cannot save this game |
| Gridlee (free for non-commercial use) | arcade, MAME 0.289 | gridlee.zip | added with its folder, runs, closes, Continue is offered |
| Robby Roto, Star Fire (same) | arcade, MAME 0.289 | robby.zip, starfire.zip | added with their folder; not played |
| Tetrade (free, MIT) | PlayStation, PCSX ReARMed | .cue and .bin | added, runs at 60 pictures a second; closing, Continue and the F1 menu work |
| Trogdor: Reburninated, SuDokuL (free, MIT) | GameCube, Dolphin 2612 | .dol | added, run to their title screens, close normally |
| Super Mario 64, Mario Kart 64, Super Smash Bros. (USA) | Nintendo 64, RMG 0.9.1 | a player's own .z64 in a ZIP | added, start, Start pressed with the key 1, saved with F5, picture with F3 shown in the library |
| Sonic Classic Collection (USA) | Nintendo DS, melonDS 1.1 | a player's own .nds in a ZIP | added, starts, menus used with keys, its saves stay in the launcher's folder |
| 38 free games and test programs, each for its own console | 16 older consoles, ten engines | the console's own files, some in a ZIP | all start, save, load and continue; the single results are in [ENGINES.md](ENGINES.md) |
| One of them for each of the 16 consoles | the same | the same | added, played with keys in the launcher's window, F5, F9, F1, closed, Continue |

All of these programs were in the package's folder; nothing was downloaded. On this PC Dolphin took Microsoft's runtime files
from its own folder, so a PC without them should run it too (not tried on such a PC).

Library with eight games of six kinds: every tab has room at 760, 900, 1280 and 1920 points wide.
With 41 games of 21 machines the row of tabs still fits at these widths. The consoles that have no room are in the list
"More"; at 760 points it scrolls to the last one with the keys, and the console chosen there gets a tab.

The package with the older consoles in it (26 December, 391 MB, `ArcadeLauncher-04A1-test-2409a67.zip`) was made from the
change that adds them, with the Capcom parts that were built for pull request 4 (their source is the same). Its own checks
pass, and `pilot_play_test.ps1` with `dino.zip` and `ffight.zip`: 131 of 131.

From the same package, added and played in one library: NeoBaja (Neo Geo), Tetrade (PlayStation), Trogdor: Reburninated
(GameCube), Penguin Brothers (MAME), Super Mario 64 (Nintendo 64) and Sonic Classic Collection (Nintendo DS). All start, show
their picture and close normally. MAME draws with Direct3D 9, which the hidden desktop of these tests does not have; there it
was started with `-video gdi`.

No Wii game and no real GameCube or PlayStation disc was tried: we have none.

The other 58 Capcom games were built and load. We have no copy of them, so nobody has played them here; online stays off for them.

The newer machines, and games known by what is in the file (26 and 27 December). Nothing was heard, and the desktop of the tests was
hidden:

| Case | Result |
|---|---|
| Lynx, Jaguar, Virtual Boy, Vectrex, Pokémon mini, 15 free games: start, picture, sound, a saved game comes back exactly, Continue | pass. "Mainframe" (Pokémon mini) follows the PC's clock, so no two runs are the same |
| ColecoVision, a game with a free replacement of its BIOS: start, picture, sound, a saved game comes back exactly, Continue | pass |
| Saturn: Disasteroids, Twelve Snakes, as `.cue` and `.chd` | they start, save and go on; a picture may come one earlier or later than before |
| Sega CD: 240p Test Suite, hazzaMCD | fail: the engine's own loading screen stays |
| DOS: SkyRoads, Jetpack, Kazugrid, God of Thunder: keys, saving, Continue | pass |
| Dreamcast: Volgarr. PlayStation 2: Xump. MSX: Triton. Play, close, Continue, close | pass |
| Adventure game: Drascula. Play, close | pass |
| A disc in a ZIP, a RAR and a file that unpacks itself: known, named, unpacked once, played | pass: an arcade set and a PlayStation 2 disc of 4 GB |
| The same, cut short, damaged or with a password | nothing is added and the launcher says why |
| The launcher is closed, or the game taken off the list, while a disc is unpacked | nothing half-done is left |
| The menu sound: each kind of action, off, off after a restart, no loudspeaker | pass |

## What was checked

| Case | Result |
|---|---|
| A game split over two folders is joined, and still there after a restart | pass |
| "+ Add games", "Add the whole folder": games in it and in folders inside it are added | pass |
| A part is missing: the ZIP that has it is named; adding it makes the game ready | pass |
| A `.rar` made by WinRAR | pass |
| Added games are still there after a restart, also in a folder with accents in its name | pass |
| Continue: The Punisher goes on where it was closed | pass (by picture) |
| Three people at one PC, nothing set; four with Players set to four | pass (by picture) |
| Two people at one keyboard, each with their own keys: dino, sfa3 | pass (by picture) |
| Replay, restore, rollback: dino, ffight, punisher, sfa, sfa3 | pass, every frame |
| Restore and rollback: KOF '97 | pass, every frame |
| Launcher to launcher with a code: ffight, punisher, sfa, sfa3, kof97, E-SRG (2), dino (3 and 4); one leaves, the host goes on | pass |
| The same through the real match service on the internet: kof97 (2), dino (3 and 4) | pass |
| A part of a game that was not prepared: noted, prepared again and started again by itself | pass |
| Every packet through that service's relay on the internet: sfa3 (2), dino (3 and 4) | pass, the same game on every frame |

## Found and fixed

- E-SRG ended by itself when some buttons were pressed: its sound program jumps where the translator did not look. It could happen to any Neo Geo game; Warrior Man does it too.
- Neo Geo games started with Enter only, while the read-me said 1. Now both start them.
- Player 2 had no keys in the Capcom games.
- A game that is only a ZIP could not host or join.
- NeoBaja's file is called neodrift.zip and was listed as "Neo Drift Out". A ZIP that has a known game's name but none of its files is now listed under its file name.

- Downloads as their makers pack them: a game in a ZIP in a ZIP, a `.neo` in a ZIP, and one ZIP with the same game for several machines. The game is listed once.
- Blue And Red closed by itself. It reaches much of its program through addresses made while it runs, and the translator did not look there. If another game does something like it, the launcher now adds the missing part and starts the game again.
- A `.chd` made from a plain `.iso` was refused with "could not read disc".
- A file for another machine now gets a message that says what it is.
- A prepared game keeps only what it needs: a big one takes 150 MB less.

## Open

- KOF '97 online: a match's recorded controls played back offline give another game from the second frame on. Both players do agree on every frame, and restore and rollback are exact. The build before this change does the same.
- Warrior Man's other file, WarriorMan_Darksoft.zip, is made for a flash cartridge and does not play. The launcher needs the .neo file.
- Sea Fighter (free, for Neo Geo) starts with a black picture. Its author's page says it does not work any more.
- **Not tested:** two PCs on two networks, controllers, sound from speakers.
