# X-Men vs. Street Fighter (Japan 960910) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of X-Men vs. Street Fighter; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *X-Men vs. Street Fighter* (Capcom, 1996, CPS-2 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation.

This is the first Japanese release, from a month before the [European one](../xmvsf/README.md) (961004). Its program
is that one's with code moved, so it is a port of its own; the launcher has them all in one tile, in its **Version**
list, with the [last Japanese release](../xmvsfj/README.md) (970113).

It has the **training mode**, the **alternative modes**, the **tag-team co-op and 2 vs 2**, **widescreen**, **custom
colours**, online play and the rest. The [European release's page](../xmvsf/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `xmvsfjr3` (Japan, 960910) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *X-Men* and *Street Fighter* are trademarks
of Marvel Characters, Inc. and Capcom Co., Ltd.

![The title screen](../../docs/screenshots/xmvsfjr3/title.png)

![Ryu in a versus match](../../docs/screenshots/xmvsfjr3/fight.png)

## What you need

- The ROM set `xmvsfjr3`: `xmvsfjr3.zip` or a folder with its files, including `xmvsfjr3`'s key file. A merged zip with its
  clones in it works too: the launcher finds each file by checksum. The European and USA sets of the same date
  (`xmvsfr1`, `xmvsfur2`) play too, in the **Region** list.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/xmvsfjr3/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=xmvsfjr3            # twice the first time
make GAME=xmvsfjr3 run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
