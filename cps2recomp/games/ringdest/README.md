# Ring of Destruction Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Ring of Destruction; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Ring of Destruction: Slammasters II* (Capcom, 1994, CPS-2 board; *Super
Muscle Bomber* in Japan) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: the third
[*Slam Masters*](../slammast/README.md) game, and a one-on-one fight with rounds and six buttons.

> **Early.** Fights play, here and online, and the code is checked instruction by instruction. It doesn't have what the
> collection's other fighting games have yet (training mode, the other modes, widescreen, colours, the Board page), and
> nobody has played it through by hand.

**No game files are included.** You need your own copy of the game: the arcade ROM set `ringdest` (Europe 940902), from a
board you own. The Hispanic and Brazilian sets of the same date (`ringdesth`, `ringdestb`) play too, in the **Region** list. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Ring of Destruction* and *Slam Masters* are
trademarks of Capcom.

![The title](../../docs/screenshots/ringdest/title.png)

![A fight](../../docs/screenshots/ringdest/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-2's video, its inputs,
the settings memory and the QSound chip.

- **Two players**, each with a keyboard layout or a gamepad of their own, and online.
- **Free play**, and straight to the title.
- **Cheats**: no damage (for each player), one-hit knockouts and infinite time.
- The board's own settings are in its test menu (the in-game menu's **Test menu**).

The black strips at the top and bottom of the picture are the game's own: it covers eight lines at each edge.
