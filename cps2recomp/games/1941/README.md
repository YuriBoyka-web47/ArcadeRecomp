# 1941: Counter Attack Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about 1941: Counter Attack; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *1941: Counter Attack* (Capcom, 1990, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: a vertical shoot-'em-up for one or two players over six
missions, with a training mode, a score attack, a caravan, a boss rush, free play, the board's own settings and cheats.

> **Beta.** The game plays through its six missions and into its second loop in made-up play and its code is checked
> instruction by instruction, but nobody has played it by hand yet, and its sound has not been listened to. Expect
> rough edges, and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `1941u` (USA, 900227), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *1941: Counter Attack* is a trademark of Capcom.

![The title](../../docs/screenshots/1941/title.png)

![A stage, with the plane's true hit box, the enemies' bodies and the points of their shots](../../docs/screenshots/1941/hitboxes.png)

![Training mode at the first boss, with its readout](../../docs/screenshots/1941/training-boss.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-1's video,
its inputs, its switches and its sound chips.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** against another
  player (rollback, as the other games). The buttons are what the game has: **Shot** (hold for the charge) and **Mega
  Crush**, which clears the screen at the cost of a bar of vitality.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **Training mode**: any of the six missions, from its start or straight at its boss, with the vitality you choose. One
  button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays your last attempt.
  Its aids: a readout of the vitality and the rank (the difficulty that rises as time passes), and a summary when a boss
  comes and at each stage's end (the time, the points scored, the vitality lost). The cheats work in training mode too.
  [All about training mode →](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the plane's true hit box (far smaller
  than the plane), the enemies' bodies and the point of every enemy shot, each a switch of its own.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first mission, no continue and no cheats; the best score is
    kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes from the first mission; the best score in
    the time is kept for each length.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a stage scrolling by with nobody on it. Its speed is yours to choose.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations.
- **Start at stage**: a new game starts at the beginning of any of the six missions.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)).
- **Cheats**: full vitality, a free Mega Crush, and invincibility for each player.
- The board's operator settings on the Board page (difficulty, level up timer, bullet speed, vitality, continue, demo
  sound, two coins to start), each as the board is set unless you choose; or the game's own test menu from the in-game
  menu.
- **Picture turned**: the game was made for a monitor stood on end. The port shows it upright by default; on its side is
  the Display page's choice for a screen you turn.
- **Slowdown** (the Game page): arcade perfect, the default: the processor waits for its memory and the video chip as on
  the board, so the game slows where and as much as the board does ([docs/TIMING.md](../../docs/TIMING.md)); or none: the
  processor overclocked, and the game never slows.
- **Straight to the title**: at a start or a reset, the board's memory test and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

## What you need

- The ROM set `1941u` (*1941: Counter Attack*, USA 900227): `1941u.zip` or a folder with the set's files. The launcher
  checks every file by checksum and tells you which is missing or different. The World and Japanese sets are not
  supported yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Playing

Download CPS-2 Recomp from the [main page](../../README.md#getting-started), choose this game's tile in the launcher and point
it at your ROM set.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.

## Building

`make GAME=1941` (see [docs/BUILDING.md](../../docs/BUILDING.md)); the game's own notes and what was checked are in
[PROGRESS.md](PROGRESS.md).
