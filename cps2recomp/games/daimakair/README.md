# Ghouls'n Ghosts (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Ghouls'n Ghosts; the [main page](../../README.md) says how to download
> and play.

An unofficial native PC port of the arcade game *Daimakaimura* (*Ghouls'n Ghosts* elsewhere; Capcom, 1988, CPS-1
board) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the version sold again in Japan, on a later board. Its 68000 runs at 12 MHz, not 10, so it slows down less
than the first boards. The first Japanese board (`daimakai`) is not supported. Its program is not the [World
release](../ghouls/README.md)'s, so it is a port of its own; the launcher has both in one tile, in its **Version**
list.

It has the **Board page**, the **cheats**, free play, save states, online play and the rest. The **Starting stage and
lives** option is this board's own: it can start a game at any stage, and the stage it starts at sets the lives. The
[World release's page](../ghouls/README.md) describes the others.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `daimakair` (Japan, the resale
version) from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Ghouls'n Ghosts* is a trademark of Capcom
Co., Ltd.

![The title screen](../../docs/screenshots/daimakair/title.png)

![Arthur in the first stage](../../docs/screenshots/daimakair/play.png)

## What you need

- The ROM set `daimakair`: `daimakair.zip` or a folder with its files. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with two buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/daimakair/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=daimakair            # twice the first time
make GAME=daimakair run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
