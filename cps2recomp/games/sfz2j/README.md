# Street Fighter Alpha 2 (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about *Street Fighter Zero 2*, the Japanese release; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Street Fighter Zero 2* (Capcom, 1996, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation.

This is the Japanese version of Street Fighter Alpha 2, and the one the [English Restoration](#in-english) is made for. Its program is
the [USA release](../sfa2/README.md)'s with code moved and a few rules of its own, so it is a port of its own; the launcher has both in
one tile, in its **Version** list. It builds the same sources, so it has what the USA one has: the **training mode**, the
**alternative modes**, **widescreen**, **custom colours**, online play and the rest. The [USA page](../sfa2/README.md) describes them.
Evil Ryu and the other forms of Zangief and Dhalsim are not in the Japanese release (the Restoration puts them in); the classic Chun-Li
and Shin Akuma are.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `sfz2j` (Japan, 960430) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Street Fighter* is a trademark of Capcom Co., Ltd.

![The title screen](../../docs/screenshots/sfz2j/title.png)

![Ryu and Dhalsim, at the sleeping elephant](../../docs/screenshots/sfz2j/fight.png)

## In English

[Street Fighter Alpha 2's English Restoration](https://arcadepatches.com/sfa2-restoration/) by Steve Gordon (strygo) is the Japanese
release with every win quote, story and ending page in English, the map's place names, and **Evil Ryu, EX Zangief and EX Dhalsim**. The
patch is not included: its kit makes three sets from your own `sfz2j.zip`, as its readme says: `sfa2ru.zip` (*Alpha 2*, USA),
`sfz2ra.zip` (*Zero 2* in English, Asia) and `sfz2rj.zip` (the Japanese text, with the same fixes and fighters). Show the launcher the
ones you want from the kit's `hbmame` folder, with `sfz2j.zip` beside them; they are then in the Version list, with everything this port
adds. The three fighters are in the VS CPU, team battle, model viewer and colour editor lists too. Version rc2 is the one supported.

![Ryu's ending in the English Restoration](../../docs/screenshots/sfz2j/restoration.png)

![Evil Ryu against Ken, in the English Restoration](../../docs/screenshots/sfz2j/evil-ryu.png)

## What you need

- The ROM set `sfz2j` (*Street Fighter Zero 2*, Japan 960430): `sfz2j.zip` or a folder with its files, including
  `sfz2j.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same English Restoration if it is that.

## Building from source

With your own ROM set in `rom/sfz2j/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=sfz2j            # twice the first time
make GAME=sfz2j run
make GAME=sfz2j check-rewrites check-widescreen
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
