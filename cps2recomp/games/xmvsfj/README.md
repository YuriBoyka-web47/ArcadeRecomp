# X-Men vs. Street Fighter (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about X-Men vs. Street Fighter's last Japanese release; the
> [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *X-Men vs. Street Fighter* (Capcom, 1996, CPS-2 board) as it
was last released in Japan, for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the last release, three months after the European one, with the win quotes and endings in Japanese, and the one the
[EX patch](#x-men-vs-street-fighter-ex) is made for. Its program is the [European release](../xmvsf/README.md)'s laid out a
little differently, so it is a port of its own; the launcher has both in one tile, in its **Version** list. It builds the same
sources, so it has everything the European one has: the **training mode**, the **alternative modes**, **tag-team co-op and
2 vs 2**, **widescreen**, **custom colours**, the **hidden character** with no code, online play and the rest. The
[European page](../xmvsf/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `xmvsfj` (Japan, 970113) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *Street Fighter* is a trademark
of Capcom Co., Ltd.; *X-Men* and its characters are trademarks of Marvel Characters, Inc.

![The title screen](../../docs/screenshots/xmvsfj/title.png)

![Ryu and Chun-Li against Rogue](../../docs/screenshots/xmvsfj/fight.png)

## X-Men vs. Street Fighter EX

[X-Men vs. Street Fighter EX](https://arcadepatches.com/xmvsf-ex/) by Steve Gordon (strygo) puts Apocalypse and Akuma on the
character screen (Apocalypse fights alone, in his own arena, with an ending of his own), and gives each other fighter two
more colours (choose with HP or HK), eight turbo speeds, and a console mode with a title menu (Versus and Training among
it). The USA version has the English Restoration's win quotes and endings.

![EX's character screen, with Apocalypse and Akuma](../../docs/screenshots/xmvsfj/ex-select.png)

![The port's training mode in EX](../../docs/screenshots/xmvsfj/ex-training.png)

The patch is not included: its kit makes the sets from your own `xmvsfj.zip`, as its readme says. Show the launcher the
`xmvsfex.zip` (USA) or `xmvsfexj.zip` (Japan) it makes in `out/hbmame`. Each is then in the launcher's Version list on X-Men vs.
Street Fighter, with everything this port adds. To have the console mode, open the game's own test menu (F2, or from the in-game
menu) and set GAME MODE to CONSOLE on its EX page (under Configuration), then Save & Exit. Version rc2 is the one supported.

- **Custom colours**: each fighter but Apocalypse has four sets (P, K, HP, HK).
- **Endless battle** and the other modes that choose for you never choose Apocalypse, who only fights on his own stage.

## X-Men vs. Street Fighter in English

[The English Restoration](https://arcadepatches.com/xmvsf-restoration/) by Steve Gordon (strygo) is this release with its win
quotes, Apocalypse's lines, tips and endings in a new English translation, and the fights as they are. (The USA version of EX
above has the same text.) Its kit makes `xmvsfre.zip` from your own `xmvsfj.zip`, as its readme says. Show it to the launcher; it is then in
the Version list. Version rc1 is the one supported.

![A win quote in the English Restoration](../../docs/screenshots/xmvsfj/restoration.png)

## What you need

- The ROM set `xmvsfj` (*X-Men Vs. Street Fighter*, Japan 970113): `xmvsfj.zip` or a folder with its files,
  including `xmvsfj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum. Japan's
  `xmvsfjr2` (961004) plays in the [European port](../xmvsf/README.md); the other Japanese dates are refused.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same EX one if it is EX.

## Building from source

With your own ROM set in `rom/xmvsfj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=xmvsfj            # twice the first time
make GAME=xmvsfj explore    # once: finds the game's code by made-up play and translates it
make GAME=xmvsfj run
make GAME=xmvsfj check FRAMES=40000 MOVIE=games/xmvsfj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
