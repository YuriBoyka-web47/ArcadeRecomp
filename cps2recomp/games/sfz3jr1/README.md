# Street Fighter Zero 3 (Japan 980727) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Street Fighter Alpha 3; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Street Fighter Zero 3* (*Street Fighter Alpha 3* elsewhere; Capcom,
1998, CPS-2 board) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the Japanese release of July 1998. The last revision, 980904, is the one [the main port](../sfa3/README.md)
plays, in every region. This one's program is that one's with code moved, so it is a port of its own; the launcher has
both in one tile, in its **Version** list.

It has the **training mode**, the **alternative modes**, **team battle and tag**, **widescreen**, **custom colours**,
online play and the rest. The [main port's page](../sfa3/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `sfz3jr1` (Japan, 980727) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Street Fighter* is a trademark of Capcom
Co., Ltd.

![The title screen](../../docs/screenshots/sfz3jr1/title.png)

![E. Honda against Ryu](../../docs/screenshots/sfz3jr1/fight.png)

## What you need

- The ROM set `sfz3jr1`: `sfz3jr1.zip` or a folder with its files, including `sfz3jr1`'s key file. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/sfz3jr1/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=sfz3jr1            # twice the first time
make GAME=sfz3jr1 run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
