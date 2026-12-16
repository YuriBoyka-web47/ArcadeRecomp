# 19XX Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about 19XX; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *19XX: The War Against Destiny* (Capcom, 1995, CPS-2 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a vertical shoot-'em-up for one or two players,
with a training mode, a score attack, a caravan, a boss rush, free play, the board's own settings and cheats. The
picture is turned upright, as the cabinet showed it.

> **Beta.** The game plays through its stages in made-up play and its code is checked instruction by instruction, but
> nobody has played it by hand yet, and its sound has not been listened to. Expect rough edges, and please
> [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `19xxu` (USA, 951207), from a
board you own, or the Asian or Japanese set of the same release. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *19XX: The War Against Destiny* is a trademark
of Capcom.

![The title](../../docs/screenshots/x19xx/title.png)

![Training mode at stage 1's boss, with the true hit box and the enemies' hit boxes](../../docs/screenshots/x19xx/practice-boss.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** against
  another player (rollback, as the other games). The buttons are called what the game calls them: **Shot** and **Bomb**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **The picture upright**: the board's monitor stood on end, and so does the picture; the Display page's Picture turned
  puts it back on its side.
- **Training mode**: any of the eight stages, from its start or straight at its boss, with the machine, ships and bombs
  you choose. One button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays
  your last attempt. A summary at each boss and stage end (the time, the points scored, ships lost, bombs used). The
  cheats work in training mode too. [All about training mode →](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: each ship's true hit box, the enemies'
  bodies and the box of every enemy shot, each a switch of its own, drawn over the picture only.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first stage, no continue and no cheats; the best score is
    kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes from the first stage, a ship for every one
    lost; the best score in the time is kept for each length.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a stage scrolling by with nobody on it. Its speed is yours to choose.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations of play.
- **Start at stage**: a new game starts at the beginning of any of the eight stages.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game names its pieces in `songs.txt`.
- **Cheats**: infinite ships, infinite bombs, and invincibility for each player.
- The board's operator settings on the Board page (difficulty, ships, bombs, extra ships, continue, demo sound), each as
  the board is set unless you choose; or the game's own test menu from the in-game menu.
- **Straight to the title**: at a start or a reset, the board's start and its warning run unseen.
- **Slowdown** (the Game page): arcade perfect, the default: the processor waits for its memory and the video chip as
  on the board, so the game slows where and as much as the board does ([docs/TIMING.md](../../docs/TIMING.md)); or none:
  the processor overclocked, and the game never slows.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

## What you need

- The ROM set `19xxu` (*19XX: The War Against Destiny*, USA 951207): `19xxu.zip` or a folder with the set's files, the
  key file `19xxu.key` among them. The Asian (`19xxar1`) and Japanese (`19xxjr2`) sets of the same release play too. The
  launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Playing

19XX comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set
(drop `19xxu.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play**
beside 19XX. From a terminal, `cps2recomp-launcher --play x19xx` starts it straight away; the game's own
program (`x19xx`, beside the launcher) runs by itself too: `x19xx --help` lists what it takes.

## Building from source

With your own ROM set in `rom/x19xx/` (ignored by Git), from the repository's top:

```sh
make GAME=x19xx            # twice the first time
make GAME=x19xx explore    # once: finds the game's code by made-up play and translates it
make GAME=x19xx run
make GAME=x19xx check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers.
