# Super Street Fighter II Turbo (USA 940223) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Super Street Fighter II Turbo; the [main page](../../README.md) says
> how to download and play.

An unofficial native PC port of the arcade game *Super Street Fighter II Turbo* (Capcom, 1994, CPS-2 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation.

This is the export release of the same date as the Japanese *Super Street Fighter II X* [the main
port](../ssf2t/README.md) plays (940223), in English. Its program differs from that one's, so it is a port of its own;
the launcher has both in one tile, in its **Version** list. The World set of the same date (`ssf2t`) is this program
but for its header, and plays here too, in the **Region** list. The USA's later revision (`ssf2tu`, 940323) is not
supported.

It has the **training mode**, the **alternative modes**, **widescreen**, **custom colours**, online play and the rest.
The [main port's page](../ssf2t/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `ssf2tur1` (USA, 940223) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Street Fighter* is a trademark of Capcom
Co., Ltd.

![The title screen](../../docs/screenshots/ssf2tur1/title.png)

![Ryu against Ken](../../docs/screenshots/ssf2tur1/fight.png)

## What you need

- The ROM set `ssf2tur1`: `ssf2tur1.zip` or a folder with its files, including `ssf2tur1`'s key file. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/ssf2tur1/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=ssf2tur1            # twice the first time
make GAME=ssf2tur1 run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
