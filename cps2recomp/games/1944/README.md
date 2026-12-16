# 1944: The Loop Master Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about 1944: The Loop Master; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *1944: The Loop Master* (Eighting/Raizing, published by Capcom, 2000,
CPS-2 board) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: the P-38 Lightning's
sixteen stages, for one or two players, with a training mode, a score attack, a caravan, a boss rush, free play, the
board's own settings and cheats.

> **Beta.** The game plays through its stages in made-up play and its code is checked instruction by instruction, but
> nobody has played it by hand yet, and its sound has not been listened to. Expect rough edges, and please
> [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `1944u` (USA, 000620), from a
board you own, or the European (`1944`) or Japanese (`1944j`) set of the same date. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom, Eighting or Raizing. *1944: The Loop Master* is a
trademark of Capcom.

![The title](../../docs/screenshots/1944/title.png)

![The first stage's boss](../../docs/screenshots/1944/boss.png)

![Training mode](../../docs/screenshots/1944/training.png)

![The hit boxes at the fourth stage's boss](../../docs/screenshots/1944/hitboxes.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** against
  another player (rollback, as the other games). The buttons are called what the game calls them: **Shot** (held: the
  charge shot), **Bomb** and **Auto shot**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **Training mode**: any of the sixteen stages, from its start or straight at its boss, with the bombs you choose. One
  button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays your last
  attempt. A summary at each boss and stage end (the time, the points, the bombs used). The cheats work in training
  mode too. [All about training mode →](../../docs/PRACTICE.md)
- **Alternative modes**, at the head of the in-game menu: **score attack** (one player and one credit from the first
  stage, no continue and no cheats; the best score is kept), **caravan** (the same against the clock: two, three or five
  minutes), **boss rush** (every boss in turn, the way between them run unseen), a **stage viewer** (a stage scrolling
  by with nobody on it) and **attract mode** (the game's own show on a loop, with its sound).
- **Start at stage**: a new game starts at the beginning of any of the sixteen stages.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)).
- **Hit boxes**, on the Cheats page and in every mode: the plane's true hit box, where each enemy and boss part can
  hit it, and the point of each enemy shot. Drawn over the picture only; they change nothing in the game.
- **Cheats**: infinite bombs and invincibility.
- The board's operator settings on the Board page (difficulty, player vitality, bombs, endless play, stage select,
  invincible, continue, demo sound), each as the board is set unless you choose; or the game's own test menu from the
  in-game menu.
- **Straight to the title**: at a start or a reset, the board's start and its warning run unseen.
- **Slowdown** (the Game page): arcade perfect, the default: the processor waits for its memory and the video chip as
  on the board, so the game slows where and as much as the board does ([docs/TIMING.md](../../docs/TIMING.md)); or none:
  the processor overclocked, and the game never slows.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

## What you need

- The ROM set `1944u` (*1944: The Loop Master*, USA 000620): `1944u.zip` or a folder with the set's files, the key file
  `1944u.key` among them. The European (`1944`) and Japanese (`1944j`) sets of the same date play too. The launcher
  checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Playing

1944 comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set
(drop `1944u.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play**
beside 1944. From a terminal, `cps2recomp-launcher --play 1944` starts it straight away; the game's own
program (`1944`, beside the launcher) runs by itself too: `1944 --help` lists what it takes.

## Building from source

With your own ROM set in `rom/1944/` (ignored by Git), from the repository's top:

```sh
make GAME=1944            # twice the first time
make GAME=1944 explore    # once: finds the game's code by made-up play and translates it
make GAME=1944 run
make GAME=1944 check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers.
