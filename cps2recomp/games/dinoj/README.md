# Cadillacs and Dinosaurs (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this project
> has ported. This page is about one version of Cadillacs and Dinosaurs; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Cadillacs: Kyouryuu Shin Seiki* (*Cadillacs and Dinosaurs* elsewhere;
Capcom, 1993, CPS-1 board with QSound) for macOS, Linux (Steam Deck included) and Windows, made by static
recompilation.

This is the Japanese release, with its own title and its story and characters' files in Japanese. Its program is the
[World release](../dino/README.md)'s with code moved, so it is a port of its own; the launcher has both in one tile,
in its **Version** list.

It has a stage to start at, the **alternative modes** (attract mode, the stage and model viewers, score attack), the
Board page, the cheats, online play and the rest. The [World release's page](../dino/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `dinoj` (Japan, 930201) from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Cadillacs and Dinosaurs* is a trademark of
its owners.

![The title screen](../../docs/screenshots/dinoj/title.png)

![Mess on the roof of the first stage](../../docs/screenshots/dinoj/play.png)

## What you need

- The ROM set `dinoj`: `dinoj.zip` or a folder with its files. A merged zip with its
  clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with three buttons or more is recommended.
- **Online**, both players need this version.

## Building from source

With your own ROM set in `rom/dinoj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=dinoj            # twice the first time
make GAME=dinoj run
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
