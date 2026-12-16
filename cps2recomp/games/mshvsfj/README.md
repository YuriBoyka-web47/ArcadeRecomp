# Marvel Super Heroes vs. Street Fighter (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Marvel Super Heroes vs. Street Fighter's last Japanese release; the
> [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Marvel Super Heroes vs. Street Fighter* (Capcom, 1997, CPS-2 board) as it
was last released in Japan, for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the release with **Norimaro** on the character screen and the win quotes and endings in Japanese, and the one the
[EX patch](#marvel-super-heroes-vs-street-fighter-ex) is made for. Its program is the [European release](../mshvsf/README.md)'s
twelve days later and laid out a little differently, so it is a port of its own; the launcher has both in one tile, in its
**Version** list. It builds the same sources, so it has everything the European one has: the **training mode**, the
**alternative modes**, **tag-team co-op and 2 vs 2**, **widescreen**, **custom colours**, the **hidden characters** with no
code, online play and the rest. The [European page](../mshvsf/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `mshvsfj` (Japan, 970707) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *Street Fighter* is a trademark
of Capcom Co., Ltd.; *Marvel Super Heroes* and its characters are trademarks of Marvel Characters, Inc.

![The title screen](../../docs/screenshots/mshvsfj/title.png)

![Norimaro against Norimaro](../../docs/screenshots/mshvsfj/fight.png)

## Marvel Super Heroes vs. Street Fighter EX

[Marvel Super Heroes vs. Street Fighter EX](https://arcadepatches.com/mshvsf-ex/) by Steve Gordon (strygo) puts Norimaro,
Cyber-Akuma and Apocalypse on the character screen, lets a team be any two fighters, gives each fighter two more colours
(choose with HP or HK), eight speeds, and a console mode with a title menu (Versus and Training among it). The USA version has
Norimaro too, and a new English translation.

![EX's character screen, with Apocalypse chosen](../../docs/screenshots/mshvsfj/ex-select.png)

![The port's training mode with EX's Norimaro and Cyber-Akuma](../../docs/screenshots/mshvsfj/ex-training.png)

The patch is not included: its kit makes the sets from your own `mshvsfj.zip`, as its readme says. Show the launcher the
`mshvsfex.zip` (USA) or `mshvsfej.zip` (Japan) it makes in `out/hbmame`. Each is then in the launcher's Version list on Marvel
Super Heroes vs. Street Fighter, with everything this port adds. To have the console mode, open the game's own test menu (F2,
or from the in-game menu) and set GAME MODE to CONSOLE on its EX page, then Save & Exit. Version rc7 is the one supported.

- **Custom colours**: each fighter has four sets (P, K, HP, HK).
- **Endless battle** and the other modes that choose for you can choose Norimaro and Cyber-Akuma; Apocalypse, who only fights on
  his own stage, is yours to choose on the character screen.

## Marvel Super Heroes vs. Street Fighter in English

[The English Restoration](https://arcadepatches.com/mshvsf-restoration/) by Steve Gordon (strygo) is this release with its win
quotes and endings in a new English translation, Norimaro's among them, and the fights as they are. (The USA version of EX above
has the same.) Its kit makes `mshvsfru.zip` (USA), and `mshvsfrj.zip`, which keeps the Japanese text, with its fixes. They hold only what
they change: show the launcher the one you want, with `mshvsfj.zip` beside it. It is then in the Version list. Version rc1 is the
one supported.

![A win quote in the English Restoration](../../docs/screenshots/mshvsfj/restoration.png)

## What you need

- The ROM set `mshvsfj` (*Marvel Super Heroes Vs. Street Fighter*, Japan 970707): `mshvsfj.zip` or a folder with its files,
  including `mshvsfj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum. Japan's
  first release (`mshvsfj2`, 970625) plays in the [European port](../mshvsf/README.md); `mshvsfj1` (970702) is refused.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same EX one if it is EX.

## Building from source

With your own ROM set in `rom/mshvsfj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=mshvsfj            # twice the first time
make GAME=mshvsfj explore    # once: finds the game's code by made-up play and translates it
make GAME=mshvsfj run
make GAME=mshvsfj check FRAMES=40000 MOVIE=games/mshvsfj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
