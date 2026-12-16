# CPS-2 Recomp

**[Join me on Discord](https://discord.gg/cyVJBEgvbE)**

[![CI](https://github.com/tmcleroy/cps2recomp/actions/workflows/ci.yml/badge.svg)](https://github.com/tmcleroy/cps2recomp/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/tmcleroy/cps2recomp?include_prereleases)](https://github.com/tmcleroy/cps2recomp/releases)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

**Unofficial native PC ports of Capcom's CPS-2 arcade games (and a CPS-1 one), for macOS, Linux (Steam Deck and
ARM64 included), Windows and Android, in one download with one launcher.** Each game's program is translated ahead of time
into C++ and runs on a machine written for this project, not an emulator. The fighting games add a full training
mode, online play with rollback, widescreen and new modes.

**[Get started →](#getting-started)**

**No game files are included.** You need your own copy of each game: its arcade ROM set (a CPS-2 game's with its key
file). Only the versions named below work for each game, and this project cannot help you get one.
[`dat/cps2recomp.dat`](dat/cps2recomp.dat) lists every set and the files each game reads, with their sizes and checksums,
for a ROM manager (clrmamepro, ROMVault) to check your sets or rebuild them.

![The model viewer: Psylocke at 1.5x, going through her animations](docs/screenshots/msh/model-viewer-psylocke.gif)

![The colour editor: Rogue's green suit turned purple and her yellows pink, colour by colour](docs/screenshots/xmvsf/colour-editor-rogue.gif)

![Training mode in Street Fighter Alpha 2, in widescreen: hit boxes, input displays, the damage readout and the frame meter](docs/screenshots/sfa2/training.gif)

![Custom colours: Morrigan in nine colourings made in the colour editor](docs/screenshots/vampire_savior/morrigan-colours-1.png)

## The games

| Game | ROM set | Notes |
| --- | --- | --- |
| [**Super Street Fighter II**](games/ssf2/README.md) (1993) | `ssf2` (World 931005) | The New Challengers: the first on the CPS-2, with bonus stages |
| [**Super Street Fighter II Turbo**](games/ssf2t/README.md) (1994) | `ssf2xjr1` (Japan 940223), [`ssf2tur1`](games/ssf2tur1/README.md) (USA 940223) | The tournament revision; Akuma and the old characters without codes; and [Super Street Fighter II EX](games/ssf2t/README.md#super-street-fighter-ii-ex), with the bonus stages, and [Ultra Street Fighter II](games/ssf2t/README.md#ultra-street-fighter-ii), with Evil Ryu and Violent Ken |
| [**Hyper Street Fighter II**](games/hsf2/README.md) (2004) | `hsf2` (USA 040202) | Every character in each game of the series' version, against each other; Akuma without a code |
| [**Street Fighter Alpha**](games/sfa/README.md) (1995) | `sfa` (Europe 950727) | [Alpha EX](games/sfa/README.md#street-fighter-alpha-ex) too, with its console mode and Akuma, Dan and M. Bison to choose |
| [**Street Fighter Alpha 2**](games/sfa2/README.md) (1996) | `sfa2u` (USA 960430) | Team battle and Marvel-style tag (2 vs 2 for four players) |
| [**Street Fighter Zero 2**](games/sfz2j/README.md) (1996) | `sfz2j` (Japan 960430) | Alpha 2's Japanese version; in English too, with Evil Ryu, with the [English Restoration](games/sfz2j/README.md#in-english) patch |
| [**Street Fighter Zero 2 Alpha**](games/sfz2al/README.md) (1996) | `sfz2al` (Asia 960826), [`sfz2alj`](games/sfz2alj/README.md) (Japan 960805) | Alpha 2's later revision, with the EX characters; the Japanese script in English too, with the [English Restoration](games/sfz2al/README.md#in-english) patch; and [Alpha 2 Gold](games/sfz2al/README.md#street-fighter-alpha-2-gold) and [Alpha 2 EX](games/sfz2al/README.md#street-fighter-alpha-2-ex), with Cammy |
| [**Street Fighter Alpha 3**](games/sfa3/README.md) (1998) | `sfa3u` (USA 980904), [`sfz3jr1`](games/sfz3jr1/README.md) (Japan 980727) | Team battle and tag; Balrog, Juni and Juli without codes; [Alpha 3 MAX](games/sfa3/README.md#street-fighter-alpha-3-max)'s ten more fighters, and Upper's six |
| [**Super Gem Fighter Mini Mix**](games/pocket_fighter/README.md) (1997) | `sgemf` (USA 970904) | |
| [**X-Men: Children of the Atom**](games/xmcota/README.md) (1994) | `xmcota` (Euro 950331) | Juggernaut, Magneto and Akuma without codes |
| [**Marvel Super Heroes**](games/msh/README.md) (1995) | `msh` (Europe 951024) | Dr. Doom and Thanos without codes |
| [**Marvel Super Heroes (Japan)**](games/mshj/README.md) (1995) | `mshj` (Japan 951117) | The last release, and the [EX](games/mshj/README.md#marvel-super-heroes-ex) patch: Anita to play, a console mode, four colours a fighter |
| [**X-Men vs. Street Fighter**](games/xmvsf/README.md) (1996) | `xmvsf` (Europe 961004), [`xmvsfjr3`](games/xmvsfjr3/README.md) (Japan 960910) | Tag-team co-op, and 2 vs 2 for four players |
| [**X-Men vs. Street Fighter (Japan)**](games/xmvsfj/README.md) (1996) | `xmvsfj` (Japan 970113) | The last release, and the [EX](games/xmvsfj/README.md#x-men-vs-street-fighter-ex) patch: Apocalypse to play, a console mode, four colours a fighter |
| [**Marvel Super Heroes vs. Street Fighter**](games/mshvsf/README.md) (1997) | `mshvsf` (Europe 970625) | Tag-team co-op, and 2 vs 2 for four players |
| [**Marvel Super Heroes vs. Street Fighter (Japan)**](games/mshvsfj/README.md) (1997) | `mshvsfj` (Japan 970707) | Norimaro, and the [EX](games/mshvsfj/README.md#marvel-super-heroes-vs-street-fighter-ex) patch: Cyber-Akuma and Apocalypse to play, a console mode, four colours a fighter |
| [**Marvel vs. Capcom**](games/mvsc/README.md) (1998) | `mvsc` (Europe 980123) | Tag-team co-op, and 2 vs 2 for four players |
| [**Super Puzzle Fighter II Turbo**](games/puzzle_fighter/README.md) (1996) | `spf2t` (Europe 960529), [`spf2tu`](games/spf2tu/README.md) (USA 960620) | A puzzle training mode and CPU battle, and the [X'](games/puzzle_fighter/README.md#x-x-prime) patch: the X' balance of HD Remix |
| [**Darkstalkers: The Night Warriors**](games/dstlk/README.md) (1994) | `dstlk` (Europe 940705) | Huitzil and Pyron at a switch |
| [**Vampire: The Night Warriors**](games/vampj/README.md) (1994) | `vampj` (Japan 940705) | Darkstalkers' Japanese version; in English too, with the [English Restoration](games/vampj/README.md#in-english) patch, and the [EX](games/vampj/README.md#darkstalkers-ex) patch: Huitzil and Pyron to play, a console mode |
| [**Night Warriors: Darkstalkers' Revenge**](games/nwarr/README.md) (1995) | `nwarr` (Europe 950316) | Huitzil and Pyron at a switch |
| [**Vampire Hunter: Darkstalkers' Revenge**](games/vhuntj/README.md) (1995) | `vhuntj` (Japan 950316) | Night Warriors' Japanese version; in English too, with the [English Restoration](games/vhuntj/README.md#in-english) patch, and the [EX](games/vhuntj/README.md#night-warriors-ex) patch |
| [**Cyberbots: Fullmetal Madness**](games/cybots/README.md) (1995) | `cybots` (Europe 950424) | Giant robots on four buttons; Super-8, Gaits, Warlock and Killer Bee at a switch |
| [**Cyberbots (Japan)**](games/cybotsj/README.md) (1995) | `cybotsj` (Japan 950420) | Cyberbots' Japanese version; its story in English with the [English Restoration](games/cybotsj/README.md#in-english) patch, and the [EX](games/cybotsj/README.md#cyberbots-ex) patch: four more pilots, a console mode |
| [**Vampire Savior**](games/vampire_savior/README.md) (1997) | `vsavj` (Japan 970519), [`vsavu`](games/vsavu/README.md) (USA 970519) | Tag team battle; in English too, with the [English Restoration](games/vampire_savior/README.md#in-english) patch, and with Donovan, Huitzil, Pyron and Dee in [Vampire Savior Arrange](games/vampire_savior/README.md#vampire-savior-arrange) |
| [**Vampire Savior 2**](games/vsav2/README.md) (1997) | `vsav2` (Japan 970913) | Donovan, Phobos and Pyron back; in English too, with the [English Translation](games/vsav2/README.md#in-english) patch, and with Gallon, Aulbath, Sasquatch and Dee in [Vampire Savior 2 Arrange](games/vsav2/README.md#vampire-savior-2-arrange); all five Darkstalkers games in one in [Darkstalkers Chronicle EX](games/vsav2/README.md#darkstalkers-chronicle-ex) |
| [**Vampire Hunter 2**](games/vhunt2/README.md) (1997) | `vhunt2` (Japan 970929) | Night Warriors' cast on Vampire Savior's engine; in English too, with the [English Translation](games/vhunt2/README.md#in-english) patch, and with Jedah, Lilith, Q-Bee, B.B. Hood and Dee in [Night Warriors 2 Arrange](games/vhunt2/README.md#night-warriors-2-arrange) |
| [**Vampire Savior Definitive**](games/vsav_definitive/README.md) (beta) | `vsavj` and `vsav2` (and `dstlk`, `nwarr`, `sfa`, `sfa2u`, `sfa3u`, `ssf2xjr1`, `msh`, `xmvsf`, `mshvsf`, `mvsc`, `xmcota`, `sgemf`, `cybots`, `sf2`, `sf2ce`, `sf2hf` for their stages) | Vampire Savior with all eighteen characters, and other games' stages |
| [**Alien vs. Predator**](games/avsp/README.md) (1994) | `avspu` (USA 940520) | Beat-'em-up: three players, a stage to start at, score attack |
| [**Armored Warriors**](games/armwar/README.md) (1994) | `armwar` (Europe 941024) | Mech beat-'em-up: three players, a stage to start at, score attack, stage and model viewers, free play, cheats |
| [**Street Fighter II: The World Warrior**](games/sf2/README.md) (1991, CPS-1) | `sf2` (World 910522) | The first, eight characters to choose; on the classic CPS-1 |
| [**Street Fighter II: Champion Edition**](games/sf2ce/README.md) (1992, CPS-1) | `sf2ce` (World 920513) | The bosses playable, mirror matches; on the classic CPS-1 |
| [**Street Fighter II: Champion Edition (Japan)**](games/sf2cej/README.md) (1992, CPS-1) | `sf2cejb` (Japan 920513), [`sf2cejc`](games/sf2cejc/README.md) (Japan 920803) | The Japanese board's own program: Japanese names and quotes, versus on 1 credit |
| [**Street Fighter II: Hyper Fighting**](games/sf2hf/README.md) (1992, CPS-1) | `sf2hf` (World 921209) | Faster, new moves and colours; on the classic CPS-1 |
| [**Street Fighter II: Hyper Fighting CSL Edition**](games/sf2hf_csl/README.md) (CPS-1 mod) | `sf2hf_csl` (Corner Store Legends Edition) | Hyper Fighting mod: ~20 colours per fighter, 2P stage select, stun/reversal callouts, cleaned-up stages |
| [**Street Fighter II: Hyper Fighting CSL Remix Edition**](games/sf2hf_cslr/README.md) (CPS-1 mod) | `sf2hf_cslr` (CSL Remix Edition) | Hyper Fighting balance mod, the first CSL mod: more even characters, Super Turbo dizzy, the CSL extras |
| [**Ghouls'n Ghosts**](games/ghouls/README.md) (1988, CPS-1) | `ghouls` (World), [`daimakair`](games/daimakair/README.md) (Japan, resale) | Platform game; classic CPS-1 with YM2151 and OKI sound |
| [**Cadillacs and Dinosaurs**](games/dino/README.md) (1993, CPS-1) | `dino` (World 930201), [`dinoj`](games/dinoj/README.md) (Japan 930201) | Beat-'em-up: three players, a stage to start at, score attack |
| [**The Punisher**](games/punisher/README.md) (1993, CPS-1) | `punisheru` (USA 930422), [`punisherj`](games/punisherj/README.md) (Japan 930422) | Beat-'em-up: two players, a stage to start at, score attack |
| [**Final Fight**](games/ffight/README.md) (1989, CPS-1) | `ffight` (World, set 1) | Beat-'em-up: two players, a stage to start at, score attack, stage viewer |
| [**Final Fight Anniversary Edition**](games/ffightae/README.md) (2022, by [Arcade Atavism](https://www.patreon.com/arcade_atavism)) | `ffightae_cps2`, made from your `ffight` and `sfa3` by [its installer](https://github.com/originalgrego/FinalFightAE-CPS2-Installer) | Arcade Atavism's CPS-2 remake of Final Fight: three players, QSound, a stage to start at, score attack, stage viewer |
| [**Captain Commando**](games/captcomm/README.md) (1991, CPS-1) | `captcomm` (World 911202) | Beat-'em-up: four players, widescreen, a stage to start at, score attack, stage viewer |
| [**Saturday Night Slam Masters**](games/slammast/README.md) (1993, CPS-1, early) | `slammastu` (USA 930713) | Wrestling: up to four players, free play, cheats |
| [**Muscle Bomber Duo**](games/mbombrd/README.md) (1993, CPS-1, early) | `mbombrd` (World 931206) | Wrestling, two against two: up to four players, free play, cheats |
| [**Ring of Destruction**](games/ringdest/README.md) (1994, CPS-2, early) | `ringdest` (Europe 940902) | Fighting: free play, cheats |
| [**Giga Wing**](games/gigawing/README.md) (1999) | `gigawing` (USA 990222) | Shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**Mars Matrix**](games/mmatrix/README.md) (2000) | `mmatrix` (USA 000412) | Takumi's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**Progear**](games/progear/README.md) (2001) | `progearu` (USA 010117) | Cave's horizontal shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**Progear (Japan)**](games/progearj/README.md) (2001) | `progearj` (Japan 010117) | *Progear no Arashi*: the Japanese board's own program, with everything Progear has |
| [**Dimahoo**](games/dimahoo/README.md) (2000) | `dimahoou` (USA 000121) | Raizing's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**1941: Counter Attack**](games/1941/README.md) (1990, CPS-1) | `1941u` (USA 900227) | Capcom's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**19XX: The War Against Destiny**](games/x19xx/README.md) (1995) | `19xxu` (USA 951207) | Vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| [**1944: The Loop Master**](games/1944/README.md) (2000) | `1944u` (USA 000620) | Raizing's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush, all sixteen stages |

Each game's page has all it does, with pictures.

| | | |
| --- | --- | --- |
| [![Street Fighter Alpha 2: training mode](docs/screenshots/sfa2/training.png)](games/sfa2/README.md) | [![Vampire Savior: training mode](docs/screenshots/vampire_savior/training.png)](games/vampire_savior/README.md) | [![Cadillacs and Dinosaurs: three players](docs/screenshots/dino/three-players.png)](games/dino/README.md) |

## Four players in Alien vs. Predator

Alien vs. Predator is a three-player game; the port adds a fourth player of its own. Choose "Four, one
chute" or "Four, a chute each" in the Board page's **Players** setting: a fourth panel at the top of the screen, a
"4P" cursor at the character select, its own credits and place in the high scores, and enemies as for three.
[More on the game's page](games/avsp/README.md#four-players).

## Four players in Armored Warriors

Armored Warriors is a three-player game, but its program has a fourth player that none of the board's settings
switch on. The port switches it on: choose "Four, one chute" or "Four, a chute each" in the Board page's **Players**
setting, with every panel laid out for four and enemies as for three.
[More on the game's page](games/armwar/README.md#four-players).

## Four players in Cadillacs and Dinosaurs

Cadillacs and Dinosaurs is a three-player game; the port adds a fourth player of its own, in `dino`. Choose "Four, a
chute each" or "Four, one chute" in the Board page's **Players** setting: the fourth's panel among the others', its
own cursor and box at the character select, the team attack with any of the others, and enemies as for three.
[More on the game's page](games/dino/README.md#four-players).

## Training mode

Every fighting game has a full training mode, from the in-game menu (not yet the two classic Street Fighter II games):

- **Hit boxes** (and throw boxes in Alpha 2 and 3), **frame data** and a **frame meter**, an **input display**, and a
  combo and damage readout (and stun, in the Street Fighter games and Pocket Fighter).
- **A dummy** that stands, crouches or jumps, guards (high, low or after the first hit), techs, gets up quickly,
  reverses, and **records and replays** what you show it, from the menu or with Coin (twice to record, once to replay)
  (each game's page says what its dummy can do).
- Health and meter refilled, a stage of your choice, and **start over** from the round's beginning with one button.

**[More about training mode →](docs/TRAINING.md)**

## Match replays

Every match you play in a fighting game, offline or online, is kept (the in-game menu's **Replays** tab lists them) to
watch again with training mode's hit boxes, input display and frame data on, from a bar of controls on the screen:
stop, a frame on or back, rewind, fast forward, slow motion, the round before or after, and a loop over one moment.
The mouse works it too: click the buttons, or drag along the timeline.
**Take over either player** from any frame and play on against what the other did, and reset to that point as
often as you like.
An online first-to set is kept whole, as one replay, with the set's score along the top as it stood at each moment.
The launcher's **Tools** tab lists them too: **Export** makes one into an MP4 video of the game alone, with none of the
replay's controls or readouts in it.

## Online play

Two players on two machines, or four on up to four in the tag-team games, with **rollback** netcode. Any mix of macOS,
Linux, the Steam Deck and Windows can play each other.

- **Host** a match from the launcher, or from the game you're playing (its menu's **Online** tab: you play on until
  someone joins), and give the other player its **code**: they type it on the launcher's **Online** page. If you've
  set your name, the match is also listed in the **lobby**, where anyone can pick it from **Online matches**. Nothing
  needs setting up on either router.
- The **waiting room** lists the players whose Online page is open: **Invite** one to a match in any game, and they
  **Accept** from their launcher.
- Both players need the same version of CPS-2 Recomp (the launcher shows yours at the top); a match on another
  version is greyed in the list. Your ROM sets may be different regions of the game: the match is the host's region
  (best effort: the same set is surest).
- Each player presses Start to come in, as at the arcade. The match uses the host's board settings (difficulty,
  timer, rounds); cheats are off.
- **Four players**: in the tag-team games, with Tag team at 2 vs 2 on the host, a match is four people, each on their
  own machine or two at a machine (**People at this machine** on the Online page), all joining with the one code.
- **Ball battle and tag team online**: in two-person matches, the host starts either from its page in the in-game menu
  (Esc), at once for both, with the host's options. The other player changes their own fighter from their menu (the
  game pauses for both meanwhile), and the mode starts again with it.
- **Training together online**: in every fighting game the host can start a **training session** for both players
  (Esc, **Training mode**, **Start**): no clock, no knock-outs, and the host drives it, its Training mode options (refills,
  hit boxes, frame data, the input display...) the same on both screens. Either player can start the round over for both.
- **Your own input delay and run-ahead**: each player chooses their own, as on Fightcade (the launcher's Online page,
  or the game's menu); the match is the same for everyone. The **input lag readout** (Display tab) shows what a
  press takes to show, online too.
- **On screen:** the players' **names** and the **score** at the top, the **win streak** of a player who keeps winning,
  and, if you like, **network stats** at the top right as on Fightcade: ping, jitter, each player's delay and
  run-ahead, and rollbacks.
- **FT3 / FT5 / FT10:** in every fighting game, the host chooses **Set format** under Host on the **Online** page.
  Everyone sees the score, and the first side to reach the target wins the set; after the machines agree on the
  result it is shown for ten seconds, counted down on the screen (time to say good games in the chat), and they
  return to the launcher. Casual keeps the score with no end.
- **Watch** a match: a host who allows spectators has **Watch** on its lobby entry once the match is under way. Up to
  eight viewers follow it, a moment behind, without touching it.
- **Chat** with the other players during a match: press T (or a gamepad's right stick, or the touch screen's Chat) and
  type, on a keyboard or your system's on-screen keyboard. It goes between the playing machines.
- A dropped connection waits for the other player to come back with the same code.

**[More about online play →](docs/ONLINE.md)**: the lobby, the waiting room, joining by address, and how rollback works.

## Everything else

- **A PC that only plays**: the launcher can open with the computer, full screen, straight into a game, and restart or
  shut the computer down from the game's menu, so a stick is all it needs (the launcher's Start up card).
- **Widescreen** in the fighting games: 16:9, with more of the stage on each side ([more](docs/PICTURE.md#widescreen)).
- **Other games' stages**: Vampire Savior Definitive, the other Vampire Savior games, the Alpha games and the Street
  Fighter II games can fight on every other fighting game's stages in the collection, as those games show them, their
  music too, the classic CPS-1 Street Fighter IIs' among them. Each needs that game's ROM set.
  With **Opponent's stages** each match is on one of the opponent's own stages from all those games, in turn: Ryu in
  Alpha 3 fights you on his Alpha 3, Alpha 2, Alpha, Street Fighter II and Gem Fighter stages
  ([more](docs/MODES.md#the-stage)).
  <img width="6144" height="4064" alt="vsav-all-stages" src="https://github.com/user-attachments/assets/71327539-0b51-499f-af01-8c0c55448471" />

- **Stage select**: the in-game menu's **Stage** tab puts the fights on the stage you choose, the game's own or
  another game's, whatever is played: arcade, versus, training, survival, the team and endless battles, and online
  (the host's choice) ([more](docs/MODES.md#the-stage)).
- **Alternative modes** in the fighting games: survival, ring out, an endless battle the game plays itself, and in
  most a tag team battle; plus a stage viewer and a model viewer that saves a character's animations as PNG frames, sheets and looping GIFs ([more](docs/MODES.md#model-viewer)).
- **Scene and stage export**: any moment of any game saved as its layers, each a see-through PNG (the scroll screens,
  the objects, and each sprite by itself), for a frame or a few seconds of them; and in the fighting games' stage viewer, a whole stage from end to
  end, each layer in full with its parallax pace ([more](docs/FEATURES.md#scene-export)).
- **Video recording**: what you play and hear saved as an MP4 that plays anywhere, the pixels sharp at 3 times the
  board's size or more, the custom soundtrack too (Alt+F12, or the menu's **Capture** tab); and **instant replay**, the
  last 30 seconds saved after they happen (Alt+Shift+F12) ([more](docs/FEATURES.md#video-recording)).
- **Speedrun timer**: a stopwatch over the picture in every game, in real time or in the game's own frames, started
  and stopped with F4 and set back with Shift+F4, and in the videos you record ([more](docs/FEATURES.md#speedrun-timer)).
- **Ball battle**, a ball game in the Vampire Savior games, the Street Fighter Alphas, the Street Fighter IIs and Marvel vs. Capcom: each fighter on a half of the stage, hitting a big ball past the other with
  their attacks, first to 3, 5 or 10 ([more](docs/COURT.md)).
- **Shoot-'em-up training mode** in Giga Wing, Mars Matrix, Progear, Dimahoo, 1941, 19XX and 1944: any stage or straight at its boss, back to the start with one
  button, or to a practice point you set anywhere, and rewind through the last half a minute ([more](docs/PRACTICE.md)); the ships' true hit boxes, the enemies' and their shots' in any mode; a score attack,
  a caravan and a boss rush; and the board's slowdown, or none ([more](docs/MODES.md#the-shoot-em-ups)).
- **The picture your way**: sharp or smooth scaling, 4:3 or square pixels (a vertical game stood upright), and RetroArch shaders (CRT, scanlines,
  xBRZ and more, or your own preset). A camera zoom follows either fighter, keeps both in view, or closes in
  and out with the fighters' distance while the health bars stay put ([more](docs/PICTURE.md)).
- **Arcade monitors and CRT TVs**: one setting (CRT output) and the game goes full screen on the CRT at the board's
  own 224 lines and exact 59.637 Hz, synced to it with a frame delay. On Windows the mode is made as the game starts
  with Switchres, as GroovyMAME does: CRT Emudriver is all it needs, no modes to install.
- **Controls**: keyboard, gamepad or arcade stick, every button changeable per player and per game, also from the in-game menu: press each direction and button as the panel shown asks (handy for a stick with no labels).
- **An in-game menu**: save states, reset and quit always in its top row, every option under the same tabs in every
  game (Game, Display, Sound, Online, Training, Modes, Stage, Cheats, Capture), rewind and a practice point, speed and
  pause, frame advance; for a keyboard, a gamepad (LB/RB change tab, X puts an option back) or the mouse. On an arcade
  monitor it is drawn at the board's own resolution, sharp on a 15 kHz CRT.
- **English, Brazilian Portuguese or Spanish** in the launcher and every game's menu: chosen once in the launcher (or
  the system's language). The games' own words are left as they are.
- **The board's speed**: the processor runs as on the real board, so every game plays at the board's speed and
  slows down where and as much as the board does: matched to real CPS-1 and CPS-2 boards' measured timing
  ([docs/TIMING.md](docs/TIMING.md)) and checked frame by frame against the boards' FPGA cores
  ([the proof](docs/ACCURACY.md)). **Slowdown → None** gives it every clock instead.
- **Run-ahead** (Auto picks as many frames as this machine can afford, never past the game's own lag) **Early frame** (experimental: a press starts the next frame at once: about 6 ms less lag) and, in the fighting games (not the Slam Masters ones), **One frame less** (experimental: the picture the game holds back a frame shown at once: 16 ms less lag, the game the same; [how it is measured](docs/LATENCY.md)), the board's operator settings, free play, rapid fire, and straight to the title at start-up.
- **Your high scores kept**: the ranking stays from one play to the next (the board forgets it at power off).
- **A custom soundtrack**: your own music files in place of the board's music ([how](docs/SOUNDTRACK.md)).
- **Multi game**: play several games one after another, such as an endless battle through every stage of each
  ([more](docs/MODES.md#multi-game)).
- **A launcher in the in-game menu's look**: your games as a grid of their last screens, title screens or covers
  (the games' arcade flyers, downloaded for you, or your own), Play and the few things set
  before a game starts; LB/RB through its tabs. **Updates** in the launcher, and a **portable mode** that keeps
  everything on a drive you carry ([the launcher](docs/LAUNCHER.md)).


## Getting started

1. Download the build for your system from the [releases page](https://github.com/tmcleroy/cps2recomp/releases) and
   unpack it.
2. Open the launcher (`CPS-2 Recomp.app`, `cps2recomp-launcher`). On its Settings tab, **Choose folder…** and pick the
   folder you keep your ROM sets in: it finds each game's set by name (`sfa2u.zip`, `sfa2u.7z`, `sfa2u.rar` or a folder of the set's files).
   Your ROM sets are only ever read.
3. Press **Play** beside a game.

While playing, Esc or `F1` opens the in-game menu (on a gamepad: the left stick's click, or Start and Select
together).

- **macOS:** the app isn't notarized: the first time, right-click it and choose Open. Move it to Applications first,
  so that it can update itself.
- **Windows:** run `cps2recomp-launcher.exe`.
- **Linux:** run `cps2recomp-launcher`.

### Android

1. Download `CPS2Recomp-android.apk` from the releases page on your phone or tablet and open it to install it
   (Android 9 or later, 64-bit ARM; allow installs from your browser or file manager when asked).
2. Open CPS-2 Recomp and press **Add ROM sets…** on its Settings tab: choose your sets' zips, 7zs or rars, as many at once as you
   like. They are copied into the app's folder.
3. Press **Play** beside a game.

The games show a stick and buttons on the screen (in the fighting games also **3P** and **3K**, all three punches or
kicks at once); a gamepad connected over Bluetooth or USB works too, and takes their
place. Back, or the screen's **Menu**, opens the in-game menu.

### Steam Deck

1. In Desktop Mode, download `CPS2Recomp-linux-x86_64.tar.gz` from the releases page, extract it, and move the
   `CPS2Recomp` folder somewhere it can stay (a new `Applications` folder in your home folder, say).
2. Copy your ROM sets into one folder on the Deck.
3. Open `cps2recomp-launcher`, **Choose folder…** on the Settings tab, and pick that folder.
4. On each game's page, press **Add to Steam**. The games then appear in Gaming Mode under **Non-Steam**.

## What you need

- The ROM set of each game you want, as named in the table above: a .zip, .7z or .rar (with its parent set's beside it if your
  collection keeps the shared files there) or a folder of its files. The launcher checks every file and says which
  is missing or different. **Other regions** of the same release work too for many games, played as the board plays in
  that region, and so do strygo's patches from [arcadepatches.com](https://arcadepatches.com/): **[every region and patch
  supported](docs/VERSIONS.md)**. Other revisions don't work: each port is made from one version's program.
  Vampire Savior Definitive needs both `vsavj` and `vsav2`, and shows the first
  Darkstalkers', Night Warriors', Alpha's, Alpha 2's, Alpha 3's, Super Turbo's, Super Gem Fighter's, Cyberbots' and five Marvel
  games' stages with `dstlk`, `nwarr`, `sfa`, `sfa2u`, `sfa3u`, `ssf2xjr1`, `msh`, `xmvsf`, `mshvsf`, `mvsc`, `xmcota`,
  `sgemf` and `cybots` too.
- macOS 13 or later (Apple silicon or Intel), Linux x86_64 or ARM64 (SteamOS included), Windows 10 or 11, 64-bit, or
  Android 9 or later on 64-bit ARM, with Vulkan.
- A gamepad or stick is recommended (six buttons for the fighting games, four for Cyberbots).

## How it works

Each game's 68000 program is translated ahead of time into C++ and compiled into that game's program, and the parts
its features touch are rewritten by hand as readable C++, each checked call by call against the game's own code. The
board (video, the QSound chip, the sound CPU, the settings memory) is code written for this project, not an emulator.
The [toolkit](docs/TOOLKIT.md) is shared by every game, so a fix or a feature there reaches all of them.

## Building from source

With your own ROM sets in `rom/<id>/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3:

```sh
make GAME=sfa2              # twice the first time
make GAME=sfa2 explore      # optional, about ten minutes: finds more of the game's code (games/<id>/entries.txt)
make collection             # every game whose ROM set is here, and the launcher
```

[docs/BUILDING.md](docs/BUILDING.md) has every platform and the checks; [docs/TOOLKIT.md](docs/TOOLKIT.md) has how the
toolkit works and how a game is added.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md) for the rules (above all: nothing
from any game, ever, and never a key). Security reports go by [SECURITY.md](SECURITY.md).

## Related projects

| Project | What |
| --- | --- |
| [satrecomp](https://github.com/tmcleroy/satrecomp) | The same kind of toolkit for Sega Saturn games |
| [recomp-common](https://github.com/tmcleroy/recomp-common) | The in-game menu, settings and launcher this project and satrecomp share |

## License and credits

[GPL-3.0-only](LICENSE). [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) has the notices in full.

- The program cipher (`machine/cps2crypt.*`) is MAME's (BSD-3-Clause), worked out by Andreas Naive and Nicola
  Salmoria. The QSound model follows MAME's (superctr, Valley Bell), and the hardware facts follow MAME's CPS-2 and
  CPS-1 drivers. The CPS-1 sound CPU's Kabuki cipher (`machine/kabuki.*`) is written from the facts MAME's
  `kabuki.cpp` publishes (Nicola Salmoria); its keys are not here: the port works each out from the player's own ROM.
- The launcher's look comes from the launcher of [wiiparty-recomp](https://github.com/arelkair/wiiparty-recomp) by
  arelkair (GPL-3.0-or-later), in `recomp-common/launcher/`.
- The programs use SDL 3 (zlib), Dear ImGui (MIT) and the Inter font (SIL OFL 1.1); the release archives carry their
  licenses.
- The Windows programs make arcade-monitor modes with [Switchres](https://github.com/antonioginer/switchres) (Chris
  Kennedy, Antonio Giner, Alexandre Wodarczyk, Gil Delescluse; GPL-2.0-or-later), downloaded at build time.

The repository holds no game data and nothing derived from it.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *Street Fighter*, *Super Puzzle
Fighter*, *Super Gem Fighter*, *Pocket Fighter*, *Vampire Savior*, *Vampire Hunter*, *Night Warriors*, *Darkstalkers*, *Mega Man*,
*Ghouls'n Ghosts*, *Strider*, *Captain Commando*, *Cyberbots*, *Giga Wing*, *Mars Matrix*, *Progear*, *Dimahoo*, *1941: Counter Attack*, *19XX: The War Against Destiny* and *1944: The Loop Master* are trademarks of Capcom Co., Ltd.; *X-Men*, *Marvel Super Heroes*,
*The Punisher* and their characters are trademarks of Marvel Characters, Inc.; *Alien vs. Predator* and *Cadillacs and Dinosaurs* are
trademarks of their owners; "CPS-1", "CPS-2" and "QSound" are names and trademarks of their owners, used here only to
say what the programs work with.
