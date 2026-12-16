# Armored Warriors Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Armored Warriors; the [main page](../../README.md) says how to download
> and play.

An unofficial native PC port of the arcade game *Armored Warriors* (Capcom, 1994, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: a mech beat-'em-up for up to three players, with free
play, a stage to start at, a score attack, viewers for its stages and mechs, the board's own settings and cheats.

> **Beta.** The game plays from start to ending, with three players and with four, and its code is checked instruction
> by instruction, but it has been played on few machines and controllers yet. Expect rough edges, and please [report
> what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `armwar` (Europe, 941024) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Armored Warriors* is a trademark of its
owners.

![The title, for up to three players](../../docs/screenshots/armwar/title.png)

![Three players: Blodia, Reptos and Guldin in one fight](../../docs/screenshots/armwar/three-players.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Three players at once**, each with a keyboard layout or a gamepad of their own; the Board page's **Players**
  setting has them sharing one coin chute or each with a chute of their own (or two; a new board takes three,
  a chute each).
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called **Attack**, **Jump** and **Weapon**.
- **The board's settings** on the Board page, as its test menu has them: players and coin chutes, difficulty
  (0-7), extend, lives (at the start and after a continue), continue and demo sound; each as the board is set unless
  chosen.
- **Free play**: Start works without a coin (off unless chosen): the credits are kept up, as the collection's other
  beat-'em-ups have it.
- **Straight to the title**: the board's start, Capcom's notice and the story run unseen.
- **Start at stage**: a new game starts at the beginning of any of stages 1-7.
- **Alternative modes** (the in-game menu): **attract mode**, all of the board's show or only the story, the
  demonstrations or the mechs' and pilots' files, with its sound on; **score attack**, one player and one credit from
  stage 1 on the board's own settings, the best score kept; the **stage viewer**, each part of the seven stages with
  nobody on it, scrolled with the stick or by itself (Infinite: every part in turn); the **model viewer**, Blodia,
  Reptos, Guldin or Fordy by themselves, on a part of a stage or on white or black, from a quarter of their size to
  25 times, moved with your controls or going through any of their animations, in slow motion if you like.
- **Rapid fire**: a button held down is pressed again and again, for the first button (Attack) or for all of them.
- **Cheats**: infinite health, infinite lives, infinite time (the stage's clock stands still).
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game's pieces are named in `songs.txt` (the story, the files, each stage's music, the bosses', the briefing,
  continue, the ending).

![The model viewer: Reptos by itself on a stage](../../docs/screenshots/armwar/model-viewer.png)

## Four players

Armored Warriors is a three-player game. Its program has a fourth player that none of the board's settings switch on:
its mech, its panel at the top of the screen, its controls and its Start button. The port switches it on and fills in
what the program left out for it.

- The Board page's **Players** setting has "Four, one chute" and "Four, a chute each".
- The port fills in what the fourth lacks: the enemies' choice of whom to go for, the scenes' places for the players
  to walk to, the stages' waits for every player, the bonus counts, the ending.
- Everything on the screen is laid out for four columns: each panel with "1P" to "4P" and the score on top, the
  portrait below with the name, lives and life bar beside it; the weapon line at the bottom with a short name
  ("VUL 26/40").
- The four meet the enemies three would. The game eases its difficulty by the continues used: the fourth's count
  too, in steps made for four.
- For four players: a gamepad each, or keys chosen for the other players on the Controllers page.

![The title for four on one chute: up to four players](../../docs/screenshots/armwar/four-players-title.png)

![Four players: Blodia, Reptos, Guldin and Fordy in one fight](../../docs/screenshots/armwar/four-players.png)

## What you need

- The ROM set `armwar` (*Armored Warriors*, Europe 941024): `armwar.zip` or a folder with the set's files, including
  `armwar.key`. The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For three players: three gamepads, or keys chosen for the second and third players on the Controllers page.

## Playing

Armored Warriors comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set
(drop `armwar.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play** beside
Armored Warriors. From a terminal, `cps2recomp-launcher --play armwar` starts it straight away; the game's own program
(`armwar`, beside the launcher) runs by itself too: `armwar --help` lists what it takes.

## Building from source

With your own ROM set in `rom/armwar/` (ignored by Git), from the repository's top:

```sh
make GAME=armwar            # twice the first time
make GAME=armwar run
make GAME=armwar check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Not done yet

- In the stage viewer some parts show black at the very top or bottom, past the map's end (under the panels in
  play); stage 3's ride moves by itself, as in play.
- The model viewer shows the mechs with the arms and legs they start with, not the parts picked up in play.
- The music is named by where it plays; seven pieces are not heard yet (some of them the other endings).

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the addresses in its sources are numbers.

[PROGRESS.md](PROGRESS.md) has how it was made and what is known of the game's memory.
