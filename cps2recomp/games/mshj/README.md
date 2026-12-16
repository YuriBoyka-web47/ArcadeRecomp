# Marvel Super Heroes (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Marvel Super Heroes' last Japanese release; the
> [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Marvel Super Heroes* (Capcom, 1995, CPS-2 board) as it
was last released in Japan, for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the last release, three weeks after the European one, and the one the [EX patch](#marvel-super-heroes-ex) is made
for. Its program is the [European release](../msh/README.md)'s laid out a little differently, so it is a port of its own; the
launcher has both in one tile, in its **Version** list. It builds the same sources, so it has everything the European one
has: the **training mode**, the **alternative modes**, **widescreen**, **custom colours**, the **hidden characters** with no
code, online play and the rest. The [European page](../msh/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `mshj` (Japan, 951117) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *Marvel Super Heroes* and its
characters are trademarks of Marvel Characters, Inc.

![The title screen](../../docs/screenshots/mshj/title.png)

![Captain America against Captain America, on the mountain lake](../../docs/screenshots/mshj/fight.png)

## Marvel Super Heroes EX

[Marvel Super Heroes EX](https://arcadepatches.com/msh-ex/) by Steve Gordon (strygo) puts Dr. Doom, Thanos and Anita on the
character screen (Anita is a fighter here, with an ending of her own), and gives every fighter four colours (a light or medium
punch or kick, the heavy punch, the heavy kick) and the game a console mode with a title menu (Versus, Training and Options).
The USA version has the English Restoration's win quotes and endings.

![EX's character screen](../../docs/screenshots/mshj/ex-select.png)

![Anita in the port's training mode](../../docs/screenshots/mshj/ex-training.png)

The patch is not included: its kit makes the sets from your own `mshj.zip`, as its readme says. Show the launcher the
`mshexu.zip` (USA) or `mshexj.zip` (Japan) it makes in its `hbmame` folder. Each is then in the launcher's Version list on Marvel Super
Heroes, with everything this port adds. To have the console mode, open the game's own test menu (F2, or from the
in-game menu) and set GAME MODE to CONSOLE on its EX page (under Configuration), then Save & Exit. Version rc2 is the one supported.

- **Custom colours**: each fighter has four sets (P, K, HP, HK), changed with the text files; a PalMod-changed ROM file is for
  the game without EX.
- **Anita** can be chosen in the model viewer and the modes that choose fighters too.

## Marvel Super Heroes in English

[Marvel Super Heroes' English Restoration](https://arcadepatches.com/msh-english-restoration/) by Steve Gordon (strygo) is this
release with its win quotes, continue prompts, tips and endings in a new English translation, and the fights as they are. (The
USA version of EX above has the same text.) Its kit makes `mshrest.zip` from your own `mshj.zip`, as its readme says. Show it to
the launcher; it is then in the Version list. Version rc1 is the one supported.

![A win quote in the English Restoration](../../docs/screenshots/mshj/restoration.png)

## What you need

- The ROM set `mshj` (*Marvel Super Heroes*, Japan 951117): `mshj.zip` or a folder with its files,
  including `mshj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum. Japan's
  first release (`mshjr1`, 951024) plays in the [European port](../msh/README.md). The Hispanic and Brazilian sets of
  951117 (`mshh`, `mshb`) play here, in the **Region** list.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same EX one if it is EX.

## Building from source

With your own ROM set in `rom/mshj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=mshj            # twice the first time
make GAME=mshj explore    # once: finds the game's code by made-up play and translates it
make GAME=mshj run
make GAME=mshj check FRAMES=40000 MOVIE=games/mshj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
