# Cyberbots (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about the Japanese release of Cyberbots; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Cyberbots: Fullmetal Madness* (Capcom, 1995, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation.

This is the Japanese version, the one the [English Restoration](#in-english) and [Cyberbots EX](#cyberbots-ex) are made for. Its story is in Japanese, with chapter titles
the English release never shows. Its program is the [European release](../cybots/README.md)'s with code moved, so it is a port of its own; the
launcher has both in one tile, in its **Version** list. It builds the same sources, so it has what the European one has: the
**training mode**, the **alternative modes**, **widescreen**, **custom colours**, online play and the rest. The
[European page](../cybots/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `cybotsj` (Japan, 950420) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Cyberbots* is a trademark of Capcom Co., Ltd.

![The title screen](../../docs/screenshots/cybotsj/title.png)

![Blodia and Reptos at Town 3](../../docs/screenshots/cybotsj/fight.png)

## In English

[Cyberbots' English Restoration](https://arcadepatches.com/cybots-restoration/) by Steve Gordon (strygo) is the Japanese release with
every story scene, ending and victory quote in English, the chapter titles the English release never showed, and the Japanese game's
play and voices. The patch is not included: its kit makes `cybotsru.zip` from your own `cybotsj.zip`, as its readme says. Show it to the
launcher, with `cybotsj.zip` beside it; it is then in the Version list, with everything this port adds. Version rc1 is the one supported.

![A story scene in the English Restoration](../../docs/screenshots/cybotsj/restoration.png)

![The end of Mary's story in the English Restoration](../../docs/screenshots/cybotsj/ending.png)

## Cyberbots EX

[Cyberbots EX](https://arcadepatches.com/cybots-ex/) by Steve Gordon (strygo) is the arcade game with everything the Saturn and
PlayStation versions added: Devilotte, Chiyomaru & Tessan and Shade to play, each with a story of their own, Zero Akuma (Zero Gouki in
Japan) in every mode, the hidden machines on a SPECIAL plate of their own, and a console mode (Arcade, Versus, Training and Options).
The USA version (`cybotsex`) has the English Restoration's words; the Japan version (`cybotsexj`) keeps the Japanese.

![EX's pilot select, nine pilots](../../docs/screenshots/cybotsj/ex-select.png)

![Reptos against Zero Akuma in EX](../../docs/screenshots/cybotsj/ex-zero-akuma.png)

The patch is not included: its kit makes the sets from your own `cybotsj.zip` and your own Japanese Saturn and PlayStation Cyberbots
discs, as its readme says. Show the launcher the `cybotsex.zip` or `cybotsexj.zip` it makes for HBMAME, with `cybotsj.zip` beside it.
Each is then in the Version list, with everything this port adds; the port's hidden characters switch gives way to EX's SPECIAL plate.
The game starts in its Arcade mode, as in HBMAME; its console mode is chosen in the board's service menu (Configuration, EX, Game mode), as the kit says. Version
rc1 is the one supported. EX's Arcade run was played here to its end; its console mode has not been tried. The kit's voiced story scenes
are for the MiSTer only.

## What you need

- The ROM set `cybotsj` (*Cyberbots: Fullmetal Madness*, Japan 950420): `cybotsj.zip` or a folder with its files, including
  `cybotsj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with four buttons or more is recommended.
- **Online**, both players need this version, and the same English Restoration or EX if it is that.

## Building from source

With your own ROM set in `rom/cybotsj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=cybotsj            # twice the first time
make GAME=cybotsj run
make GAME=cybotsj check-widescreen
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
