# Street Fighter II: Champion Edition (Japan 920803) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Champion Edition; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Street Fighter II′* (*Champion Edition*; Capcom, 1992, CPS-1 board)
for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the last of the Japanese releases, of August 1992. The bosses have their Japanese names, the win quotes are in
Japanese, and the board has the operator's switch for a versus match on one credit. Its program is the [other Japanese
version](../sf2cej/README.md)'s (920513) with code moved, so it is a port of its own; the launcher has them all in one
tile, in its **Version** list.

It has the **training mode**, the **alternative modes** (the Ball battle among them), **widescreen**, **custom
colours**, online play and the rest. The [other Japanese version's page](../sf2cej/README.md) describes them, and what
is its own.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `sf2cejc` (Japan, 920803) from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Street Fighter* is a trademark of Capcom
Co., Ltd.

![The title screen](../../docs/screenshots/sf2cejc/title.png)

![Ryu beats Balrog, the claw, in his own stage](../../docs/screenshots/sf2cejc/fight.png)

## What you need

- The ROM set `sf2cejc`: `sf2cejc.zip` or a folder with its files. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/sf2cejc/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=sf2cejc            # twice the first time
make GAME=sf2cejc run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
