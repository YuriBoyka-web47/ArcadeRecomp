# Darkstalkers (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about *Vampire: The Night Warriors*, the Japanese release; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Vampire: The Night Warriors* (Capcom, 1994, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation.

This is the Japanese version of Darkstalkers, and the one the [English Restoration](#in-english) and [Darkstalkers EX](#darkstalkers-ex) are made for. Its program is the
[European release](../dstlk/README.md)'s laid out a little differently, so it is a port of its own; the launcher has both in one
tile, in its **Version** list. It builds the same sources, so it has everything the European one has: the **training mode**, the
**alternative modes**, **widescreen**, **custom colours**, the **hidden characters** at a switch, online play and the rest. The
[European page](../dstlk/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `vampj` (Japan, 940705) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Darkstalkers*, *Vampire* and *Night Warriors* are
trademarks of Capcom Co., Ltd.

![The title screen](../../docs/screenshots/vampj/title.png)

![Gallon against Gallon, in London](../../docs/screenshots/vampj/fight.png)

## In English

[Darkstalkers' English Restoration](https://arcadepatches.com/dstlk-restoration/) by Steve Gordon (strygo) is the Japanese release with its win quotes, endings and all 85 continue tips in a new English translation, the voices the USA version muted, the Western names, and free play in the test menu.
The patch is not included: its kit makes `vamprest.zip` from your own `vampj.zip`, as its readme says. Show the launcher the one in the
kit's `hbmame` folder; it is then in the Version list, with everything this port adds. Version rc2 is the one supported.

![A win quote in the English Restoration](../../docs/screenshots/vampj/restoration.png)

## Darkstalkers EX

[Darkstalkers EX](https://arcadepatches.com/dstlk-ex/) by Steve Gordon (strygo) puts Huitzil and Pyron on the character screen, with
Arcade runs and endings of their own, and adds a console mode (Arcade, Versus, Training and Options), restored moves and animations, and
the Night Warriors colours. The USA version (*Darkstalkers EX*) has the English Restoration's words; *Vampire EX* keeps the Japanese.

![EX's character screen, all twelve fighters](../../docs/screenshots/vampj/ex-select.png)

![Talbain against Pyron in EX's Arcade run](../../docs/screenshots/vampj/ex-pyron.png)

The patch is not included: its kit makes the sets from your own `vampj.zip`, as its readme says. Show the launcher the
`dstlkex.zip` (USA) or `dstlkexj.zip` (Japan) it makes for HBMAME. Each is then in the launcher's Version list, with everything this
port adds; the port's custom colours leave EX's own alone (a PalMod file of the Japanese set's would undo them), and its hidden
characters switch gives way to EX's roster. Version rc1 is the one supported. EX's Arcade run was played here to its end, Huitzil and
Pyron among the opponents; its console mode has not been tried by hand.

## What you need

- The ROM set `vampj` (*Vampire: The Night Warriors*, Japan 940705): `vampj.zip` or a folder with its files, including
  `vampj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same English Restoration or EX if it is that.

## Building from source

With your own ROM set in `rom/vampj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=vampj            # twice the first time
make GAME=vampj run
make GAME=vampj check FRAMES=30000 MOVIE=games/vampj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
