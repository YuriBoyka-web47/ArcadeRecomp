# Vampire Savior (USA) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Vampire Savior; the [main page](../../README.md) says how to download
> and play.

An unofficial native PC port of the arcade game *Vampire Savior: The Lord of Vampire* (Capcom, 1997, CPS-2 board) for
macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the export release, of the same date as the [Japanese one](../vampire_savior/README.md) the main port plays,
in English, with the names the game has outside Japan (B.B. Hood, Talbain, Lord Raptor, Rikuo, Hsien-Ko). Its program
is that one's but for a few instructions, so it is a port of its own; the launcher has them all in one tile, in its
**Version** list. The European, Asian, Hispanic and Brazilian sets of the same date are this program but for the
region, and play here too, in the **Region** list.

It has the **training mode**, the **alternative modes**, **widescreen**, **custom colours**, the **hidden
characters**, online play and the rest. The [Japanese release's page](../vampire_savior/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `vsavu` (USA, 970519) with its
key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Darkstalkers* and *Vampire Savior* are
trademarks of Capcom Co., Ltd.

![The title screen](../../docs/screenshots/vsavu/title.png)

![Demitri against Sasquatch](../../docs/screenshots/vsavu/fight.png)

## What you need

- The ROM set `vsavu`: `vsavu.zip` or a folder with its files, including `vsavu`'s key file. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/vsavu/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=vsavu            # twice the first time
make GAME=vsavu run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
