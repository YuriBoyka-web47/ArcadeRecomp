# Testing guide: add a game and play

For the test package `ArcadeLauncher-04A1-test-<commit>.zip`. The package is not in Git: Ans sends it to you.
Unpack it into a new folder and open `arcade-launcher.exe`. `READ ME FIRST.txt` has the steps and the keys.

## Free games to test with

Their own makers give these away. We added and played each one with this launcher.

| Game | Where | Which file |
|---|---|---|
| NeoBaja (racing) | https://github.com/gregcmartin/neobaja | `roms/neodrift.zip` |
| E-SRG 2.0.0 | https://github.com/emmulator/neo-geo-e-srg/releases/tag/v2.0.0 | `e-srg-neogeo-2.0.0.zip` |
| Warrior Man (racing, shooting, fighting) | https://nicoklem.itch.io/warrior-man | `Warrior Man.neo`, not the Darksoft or BackBit file |
| 1ST Defence (tower defence, 2 players) | https://tss-homebrew-studios.itch.io/1st-defence-the-final-upgrade | `1stdef.7z` as downloaded |
| Seraph Zero (shooter, 2 players) | https://nasprich.itch.io/seraph-zero | `Seraph Zero v1.0.zip` as downloaded |
| Bubble Open, demo (tennis) | https://neslou.itch.io/bubble-open | the NeoSD file, `bubbleopen-demo1-neo-test.zip` |
| Blue And Red (action) | https://kaijuwasp.itch.io/blue-and-red-fight-the-robots-arcade-edition | the whole ZIP as downloaded; its `.chd` and `.cue` also work |

On itch.io, "No thanks, just take me to the downloads" gives the file without paying.

These seven are Neo Geo games. A new one is prepared once, by itself, right after you add it (up to three at a time; more are
prepared at their first Play). That took under a minute here. After that a game starts at once.

**Games of other machines.** These are free too, and we played them:

| Game | Where | Which file |
|---|---|---|
| Gridlee, Robby Roto, Star Fire (arcade, 1979 to 1983) | https://www.mamedev.org/roms/ | the ZIP of each game. Free for non-commercial use: the page asks you to agree |
| Tetrade (PlayStation) | https://github.com/Logan-Campbell/Tetrade/releases/tag/v1.0 | `TETRADE_PSX.cue` and `TETRADE_PSX.bin`, in one folder |
| Trogdor: Reburninated (GameCube) | https://github.com/Mode8fx/Trogdor-Reburninated/releases | the `gamecube` ZIP, unpacked; add its `.dol` |
| SuDokuL (GameCube) | https://github.com/Mode8fx/SuDokuL/releases | the `gamecube` ZIP, unpacked; add its `.dol` |

**Games of the older consoles.** Free as well, from their authors' own pages, and all of them ran here:

| Console | Game | Where |
|---|---|---|
| NES | Nova the Squirrel, Thwaite | https://github.com/NovaSquirrel/NovaTheSquirrel/releases, https://github.com/pinobatch/thwaite-nes/releases |
| Super Nintendo | Castle Platformer | https://github.com/undisbeliever/castle_platformer/releases |
| Game Boy, Color | Libbet and the Magic Floor, µCity | https://github.com/pinobatch/libbet/releases, https://github.com/AntonioND/ucity/releases |
| Game Boy Advance | Celeste Classic | https://github.com/JeffRuLz/Celeste-Classic-GBA/releases |
| Mega Drive | Miniplanets, Speedrun Tower | https://github.com/sikthehedgehog/miniplanets, https://github.com/huguesjohnson/speedrun-tower/releases |
| Master System, Game Gear, SG-1000, Neo Geo Pocket, WonderSwan and Color, Atari 7800 | Cracky, Mazy 2 | http://inufuto.web.fc2.com |
| WonderSwan Color | WonderCell | https://github.com/joffb/wondercell/releases |
| PC Engine | three small sample programs | https://github.com/yhzmr442/P.C.Engine |
| Atari 2600 | 2048, Berta and Butterflies | https://github.com/unwiredben/2048-2600, https://github.com/vandalton/BertaAndButterflies/releases |

**Games of the newer machines.** Free too, and played here:

| Machine | Game | Where |
|---|---|---|
| Atari Lynx | Cracky, Mazy 2, TreeJumper | http://inufuto.web.fc2.com, https://github.com/OldAtAtari/TreeJumper |
| Atari Jaguar | Downfall, 2048, Jag Ball | https://reboot-games.com, https://github.com/toarnold/jag2048, https://github.com/42Bastian/JaguarDemos |
| Virtual Boy | VUEngine Platformer Demo, SPONG, Virtual Breakout | https://github.com/VUEngine, https://github.com/czarh85/virtual-breakout |
| Vectrex (needs your own system file) | E-SRG, Croc and Doc | https://github.com/emmulator/vectrex-e-srg/releases, https://github.com/albrechu/CrocNDoc/releases |
| Pokémon mini | Controller Test, Mini Cookie | https://github.com/gus33000/pokemon-mini-controller-test/releases, http://sebastianmihai.com |
| Saturn | Disasteroids, Twelve Snakes | https://github.com/slinga-homebrew/Disasteroids/releases, https://github.com/slinga-homebrew/Twelve-Snakes/releases. The ZIP of Disasteroids has no music: put the four `.WAV` files of https://github.com/slinga-homebrew/Disasteroids beside its `.cue`, or it does not start |
| DOS | SkyRoads, Jetpack, Kazugrid | http://www.bluemoon.ee/history/skyroads, https://www.adeptsoftware.com/jetpack, https://mateusz.fr/kazugrid |
| Dreamcast | Volgarr the Viking | http://volgarr.rkd.zone |
| PlayStation 2 (needs your own system file) | Xump, Fruit'Y | https://www.retroguru.com/xump, https://www.retroguru.com/fruity |
| Adventure games | Beneath a Steel Sky, Drascula, Flight of the Amazon Queen, Lure of the Temptress | https://www.scummvm.org/games |
| MSX | Triton, Westen House, XRacing, XSpelunker, Transball | https://github.com/santiontanon |

Not played: 32X, PC Engine CD, Game & Watch. A Sega CD test disc stays on its loading screen.

Developers get the files of the cartridge machines and DOS at once with `bash scripts/get_free_games.sh "/a/new/folder"`.

**Capcom games:** we know of no free ones. Please test with the ZIPs you already own. We played `dino`, `ffight`, `sfa`,
`sfa3u` and `punisheru`. The other 58 Capcom games in the package were only built and loaded, so your copies of those
tell us most. Please do not put game files in Git, issues or pull requests.

## What to check

Note pass, fail or not tested for each.

1. **Add:** press "+ Add games", or put the file in the folder `games`. The game appears with the right name. The same
   window has "Add the whole folder": it adds every game in it, also from folders inside it (three deep).
2. **Play:** double-click the game, or press Play. Picture, sound, keyboard and a controller. Coin is 5, start is 1, F1 opens the menu.
3. **Keep:** close the launcher and open it again. The game is still there and does not need adding again.
4. **Save:** F5 saves, F9 loads, F6 and F7 change the slot.
5. **Continue:** close a game in the middle, then press Continue. It goes on where you were.
6. **Two at one keyboard:** player 2 has I J K L to move, F G H and V B N to attack, 6 coin, 2 start (Neo Geo: 7 8 9 0
   to attack).
7. **Three or four at one PC:** players 3 and 4 need controllers. Cadillacs seats three; for four, set Players on its
   board page (F1).
8. **The sound of the menus:** the launcher makes a soft click when you move or choose. Settings, Audio, "Menu sounds" turns it
   off. Please say whether you like it: it may go again.

## Games of other machines

This part is new and stands apart from the rest. Say so if you want it in a review of its own.

Everything that plays them is in the package. Nothing is downloaded: you only add games.

- **Arcade games of other makers** are played by MAME. The ZIP must be the one MAME 0.289 expects.
  MAME may show a short notice the first time: press a key. Some games cannot be saved with F5; the game's page says so.
- **Wii and GameCube** games are played by Dolphin. In it Shift+F1 saves, F1 loads and Esc ends the game.
- **PlayStation** games need no BIOS. F1, F5 and F9 are the same as in our own games.
- **Nintendo 64** games (`.z64`, `.n64`, `.v64`, also in a ZIP) are played by RMG. F5 saves, F9 loads. F3 takes a picture,
  which the library then shows.
- **Nintendo DS** games (`.nds`, also in a ZIP) are played by melonDS. The mouse is the pen. Shift+F1 saves, F1 loads.
- **Older consoles** (NES, Super Nintendo, Game Boy, Color and Advance, Mega Drive, Master System, Game Gear, SG-1000,
  Neo Geo Pocket, WonderSwan, PC Engine, Atari 2600 and 7800): add the game's file, also in a ZIP. No BIOS. F1, F5, F9 and
  Continue are the same as in our own games, and F1, Controls, names every button. We had free games only, so **your own
  cartridge games tell us most**: please note the game, whether picture and sound are right, and whether it saves.
- **Atari Lynx and Jaguar, ColecoVision, Vectrex, Virtual Boy, Pokémon mini, Game & Watch, 32X:** the game's file, also in a ZIP. F1,
  F5, F9 and Continue are the same as in our own games.
- **Saturn, Sega CD, PC Engine CD:** the disc image, `.cue` with its files, or `.chd`. The same keys.
- **DOS:** the game's ZIP, as it is. The keys are the PC's own, so the menu is on F12.
- **Dreamcast** (`.cdi`, `.gdi`), **PlayStation 2** (`.iso`), **adventure games** (the game's folder, or a ZIP of it) and **MSX** (`.rom`, `.mx1`,
  `.mx2`) open in programs of their own: Flycast, PCSX2, ScummVM and openMSX. F5 and F9 save and load; in ScummVM the menu is on
  Ctrl+F5.
- **Your own system file** is needed for ColecoVision, Vectrex, 32X, PC Engine CD and PlayStation 2. Add it like a game: the
  launcher knows it by its contents. Without it the game waits under "Missing" and says which file it needs.
- **Downloads as they are:** a disc or an arcade set in a ZIP, RAR, 7z or a file that unpacks itself can be added without unpacking it.
  Please note any that the launcher does not know, or names wrongly.
- The keys of each are in `READ ME FIRST.txt`. None of these machines is online here.

## Online, with two PCs

2, 3 and 4 players work online in our tests, through the real match service and its relay on the internet, but every
launcher was on one PC. A test between two homes is the one we miss most.

1. Both PCs use the same package and the same game file.
2. On one PC choose the game and press "Host match". Send the short code it shows. For 3 or 4 players, set the number
   first.
3. On the other PCs open "Private match", paste the code and press Join.

- Capcom games that can host: `dino` (2 to 4 players), `ffight`, `punisher`, `sfa` and `sfa3` (2). For all others it is
  switched off until they are tested.
- The package has the address of a match service in `online_service.txt`: cps2recomp's own, run by its author. It gives
  the short codes and helps when two networks cannot reach each other. The file is not in Git. Without it the launcher
  uses direct codes, for two people.

## What to send back

The game, the file's name, what you did and what the message said. `user\config\neogeo-launcher\cps\<game>\game.log`
helps for a Capcom game. Never send game files.
