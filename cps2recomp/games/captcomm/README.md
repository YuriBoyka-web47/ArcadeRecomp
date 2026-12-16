# Captain Commando Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Captain Commando; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Captain Commando* (Capcom, 1991, classic CPS-1 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a beat-'em-up for up to four players, with
widescreen, online play, a stage to start at, score attack and a stage viewer.

> **Beta.** Its code is checked instruction by instruction, and every stage has been started, but nobody has played
> it from start to end by hand yet.

**No game files are included.** You need your own copy of the game: the arcade ROM set `captcomm` (World 911202) or `captcommj` (Japan 911202), from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Captain Commando* is a trademark of Capcom.

![The title](../../docs/screenshots/captcomm/title.png)

![Stage 1, in widescreen](../../docs/screenshots/captcomm/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, the
CPS-B-21's multiplier, four players' inputs, the DIP switches, and YM2151 + OKI MSM6295 sound.

- **Four players at once**, each with a keyboard layout or a gamepad of their own, and online.
- **Widescreen**: the stages fill 16:9. Only the picture is wider; the game plays as it does in 4:3.
- **Play options**: free play, straight to the title, a player select for all four players (the board gives each place its
  own character), and a start at any of the nine stages.
- **Alternative modes**: score attack (one credit, no continue, the best score kept), a stage viewer with every part of
  every stage, and attract mode, all of it or only the story, the fights or the ranking.
- **Custom soundtrack**, **side art** beside a 4:3 picture, and the board's own **DIP switches** on the Board page.
- **Cheats**: infinite health, lives and time.
