# Night Warriors (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about *Vampire Hunter: Darkstalkers' Revenge*, the Japanese release; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Vampire Hunter: Darkstalkers' Revenge* (Capcom, 1995, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation.

This is the Japanese version of Night Warriors, and the one the [English Restoration](#in-english) is made for. Its program is the
[European release](../nwarr/README.md)'s laid out a little differently, so it is a port of its own; the launcher has both in one
tile, in its **Version** list. It builds the same sources, so it has everything the European one has: the **training mode**, the
**alternative modes**, **widescreen**, **custom colours**, the **hidden characters** at a switch, online play and the rest. The
[European page](../nwarr/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `vhuntj` (Japan, 950316) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Darkstalkers*, *Vampire* and *Night Warriors* are
trademarks of Capcom Co., Ltd.

![The title screen](../../docs/screenshots/vhuntj/title.png)

![Zabel and Donovan on Zabel's stage](../../docs/screenshots/vhuntj/fight.png)

## In English

[Night Warriors' English Restoration](https://arcadepatches.com/nwarr-restoration/) by Steve Gordon (strygo) is the Japanese release with its 323 win quotes, its endings and the epilogues every export version skipped in a new English translation, with the Night Warriors title, the Western names and the English test menu.
The patch is not included: its kit makes `nwarrru.zip` from your own `vhuntj.zip`, as its readme says. Show the launcher the one in the
kit's `hbmame` folder; it is then in the Version list, with everything this port adds. Version rc2 is the one supported.

![An ending in the English Restoration](../../docs/screenshots/vhuntj/restoration.png)

## Night Warriors EX

[Night Warriors EX](https://arcadepatches.com/nwarr-ex/) by Steve Gordon (strygo) adds a console mode (Arcade, Versus, Training and
Options, each match with a pause menu), and the first Darkstalkers' stage music, colours and scenery, each with its own
setting. The USA version has the English Restoration's words; *Vampire Hunter EX* keeps the Japanese. Its kit makes `nwarrex.zip` (USA)
or `nwarrexj.zip` (Japan) from your own `vhuntj` and `vampj` sets; show the launcher the one it makes for HBMAME, and it is in the
Version list. Version rc1 is the one supported.

The console mode is a setting of the board's: in the test menu, Configuration, EX, Game mode, then Save & exit.

![Night Warriors EX's title screen](../../docs/screenshots/vhuntj/ex-title.png)

## What you need

- The ROM set `vhuntj` (*Vampire Hunter: Darkstalkers' Revenge*, Japan 950316): `vhuntj.zip` or a folder with its files, including
  `vhuntj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same English Restoration or EX if it is that.

## Building from source

With your own ROM set in `rom/vhuntj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=vhuntj            # twice the first time
make GAME=vhuntj run
make GAME=vhuntj check FRAMES=30000 MOVIE=games/vhuntj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
