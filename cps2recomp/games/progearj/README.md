# Progear (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Progear's Japanese release; the [main page](../../README.md)
> says how to download and play.

An unofficial native PC port of the arcade game *Progear no Arashi* (*Progear* outside Japan; Cave, published by Capcom,
2001, CPS-2 board) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a horizontal shoot-'em-up for one or two
players, with a training mode, a score attack, a caravan, a boss rush, free play, the board's own settings and cheats.

> **Beta.** The game plays through its stages in made-up play and its code is checked
> instruction by instruction, but nobody has played it by hand yet, and its sound has not been listened to. Expect rough
> edges, and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `progearj` (Japan, 010117), from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Cave. *Progear* is a trademark of Capcom.

![The title](../../docs/screenshots/progearj/title.png)

![Training mode with the ships' true hit box, the points of the enemies' shots and the enemies' bodies](../../docs/screenshots/progearj/practice.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

It is the [USA release](../progear/README.md)'s program with some of its code moved, its own text and its own title, so it is a
port of its own, built from that one's sources; the launcher has both in one tile, in its **Version** list. It has
everything that one has, and works as its page says: training mode, the hit boxes, score attack, caravan, boss rush, the
stage viewer, attract mode, start at stage, the custom soundtrack, the cheats, the Board page, slowdown as the board's,
and online play.

- **The characters speak**, as the Japanese board has it (the USA release has that as a switch).
- **Online**, both players need this version: the USA and Asian boards' program is another one.
- **The port's own menus** are in English, and name the pilots and gunners as the USA release does.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

## What you need

- The ROM set `progearj` (*Progear no Arashi*, Japan 010117): `progearj.zip` (with `progear.zip` beside it if your
  collection keeps the shared graphics and sound there) or a folder with the set's files, the key file `progearj.key`
  among them. The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Playing

Progear comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set (drop
`progearj.zip` or its folder on the window, or choose the folder you keep your sets in), then choose Japan in
Progear's **Version** list and press **Play**. From a terminal, `cps2recomp-launcher --play progearj` starts it straight away; the game's own program
(`progearj`, beside the launcher) runs by itself too: `progearj --help` lists what it takes.

## Building from source

With your own ROM set in `rom/progearj/` (ignored by Git), from the repository's top:

```sh
make GAME=progearj            # twice the first time
make GAME=progearj explore    # finds more of the game's code by made-up play, if you want it
make GAME=progearj run
make GAME=progearj check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers.
