# Saturday Night Slam Masters Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Saturday Night Slam Masters; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Saturday Night Slam Masters* (Capcom, 1993, CPS-1 board with QSound;
*Muscle Bomber* in Japan) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a wrestling
game for up to four players.

> **Early.** Matches play, here and online, and the code is checked instruction by instruction. It doesn't have most of what
> the collection's other games have yet (widescreen, modes, the Board page), and nobody has played it through by hand.

**No game files are included.** You need your own copy of the game: the arcade ROM set `slammastu` (USA 930713), from a
board you own. The World set (`slammast`) and Japan's *Muscle Bomber* (`mbomberj`) of the same date play too, in the
**Region** list. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Saturday Night Slam Masters* and *Muscle
Bomber* are trademarks of Capcom.

![The title](../../docs/screenshots/slammast/title.png)

![A match](../../docs/screenshots/slammast/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, four
players' inputs, the settings memory and the QSound chip.

- **Up to four players**, each with a keyboard layout or a gamepad of their own, and online.
- **Free play**, and straight to the title.
- **Cheats**: infinite health, infinite time, and worn out in one hit (for wrestlers the computer plays).
- The board's own settings are in its test menu (the in-game menu's **Test menu**).
