# Add a game and play: test results

25 December 2026, Windows 11 Pro, build 26300. All runs hidden, on one PC. Where to get the free games: TESTING-GUIDE.md. "Played" means coin, start and play with keys.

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
| 1ST Defence (free, its maker's page) | 1stdef-mame.zip | + Add games | pass | exact restore: pass | 2: pass (without the launchers) |

The other 58 Capcom games were built and load. We have no copy of them, so nobody has played them here; online stays off for them.

## What was checked

| Case | Result |
|---|---|
| A game split over two folders is joined, and still there after a restart | pass |
| A part is missing: the ZIP that has it is named; adding it makes the game ready | pass |
| A `.rar` made by WinRAR | pass |
| Added games are still there after a restart, also in a folder with accents in its name | pass |
| Continue: The Punisher goes on where it was closed | pass (by picture) |
| Three people at one PC, nothing set; four with Players set to four | pass (by picture) |
| Two people at one keyboard, each with their own keys: dino, sfa3 | pass (by picture) |
| Replay, restore, rollback: dino, ffight, punisher, sfa, sfa3 | pass, every frame |
| Restore and rollback: KOF '97 | pass, every frame |
| Launcher to launcher with a code: ffight, punisher, sfa, sfa3, kof97, E-SRG (2), dino (3 and 4); one leaves, the host goes on | pass |
| The same through the real match service on the internet: dino (3 and 4) | pass |
| Every packet through that service's relay on the internet: sfa3 (2), dino (3 and 4) | pass, the same game on every frame |

## Found and fixed

- E-SRG ended by itself when some buttons were pressed: its sound program jumps where the translator did not look. It could happen to any Neo Geo game; Warrior Man does it too.
- Neo Geo games started with Enter only, while the read-me said 1. Now both start them.
- Player 2 had no keys in the Capcom games.
- A game that is only a ZIP could not host or join.
- NeoBaja's file is called neodrift.zip and was listed as "Neo Drift Out". A ZIP that has a known game's name but none of its files is now listed under its file name.

## Open

- KOF '97 online: a match's recorded controls played back offline give another game from the second frame on. Both players do agree on every frame, and restore and rollback are exact. The build before this change does the same.
- Warrior Man's other file, WarriorMan_Darksoft.zip, is made for a flash cartridge and does not play. The launcher needs the .neo file.
- 1ST Defence comes as a ZIP in a ZIP in a .7z. The launcher opens one layer less: unpack the .7z once.
- Sea Fighter (free, for Neo Geo) starts with a black picture. Its author's page says it does not work any more.
- **Not tested:** two PCs on two networks, controllers, sound from speakers.
