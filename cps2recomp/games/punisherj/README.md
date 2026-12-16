# The Punisher (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of The Punisher; the [main page](../../README.md) says how to download
> and play.

An unofficial native PC port of the arcade game *The Punisher* (Capcom, 1993, CPS-1 board with QSound) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation.

This is the Japanese release, with what its characters say in Japanese. Its program is the [USA
release](../punisher/README.md)'s with code and data of its own, so it is a port of its own; the launcher has both in
one tile, in its **Version** list.

It has a stage to start at, the **alternative modes** (attract mode, the stage and model viewers, score attack),
**widescreen**, the Board page, the cheats, online play and the rest. The [USA release's page](../punisher/README.md)
describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `punisherj` (Japan, 930422)
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *The Punisher* and its characters are
trademarks of Marvel Characters, Inc.

![The title screen](../../docs/screenshots/punisherj/title.png)

![The Punisher on Scully's bus](../../docs/screenshots/punisherj/play.png)

## What you need

- The ROM set `punisherj`: `punisherj.zip` or a folder with its files. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with three buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/punisherj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=punisherj            # twice the first time
make GAME=punisherj run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
