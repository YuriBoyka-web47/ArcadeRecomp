# Final Fight Anniversary Edition Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Final Fight Anniversary Edition; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of *Final Fight Anniversary Edition*, Arcade Atavism's remake of Capcom's 1989 *Final
Fight* for the CPS-2 board, for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a
beat-'em-up for up to three players, with free play, a stage to start at, score attack, attract mode show selection,
stage viewer, the board's settings, a custom soundtrack and cheats.

> **Made by Arcade Atavism: [patreon.com/arcade_atavism](https://www.patreon.com/arcade_atavism).** Final Fight
> Anniversary Edition is the work of grego2d, Gnawtor and griefspammer, the team behind Final Fight 30th Anniversary
> Edition, who brought it to the CPS-2 and released it on 31 August 2022. It is their game, not this project's: get
> it with [their installer](https://github.com/originalgrego/FinalFightAE-CPS2-Installer), and support them on their
> page.

> The game plays from start to ending, with three players, and its code is checked instruction by instruction, but it
> has been played on few machines and controllers yet. Expect rough edges, and please [report what you
> find](#feedback-and-contributing).

**No game files are included.** Anniversary Edition is not sold or dumped from a board: you make it yourself, from
your own *Final Fight* (`ffight`, World) and *Street Fighter Alpha 3* (`sfa3`) arcade sets, with its makers'
installer (below). This project cannot help you get either set.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Arcade Atavism. *Final Fight* is a
trademark of Capcom.

![The title](../../docs/screenshots/ffightae/title.png)

![Three players: Cody, Haggar and Guy on Stage 3, West Side](../../docs/screenshots/ffightae/play.png)

## What it is

Anniversary Edition is Final Fight's World program, reworked to run on a CPS-2 board: QSound stereo music and effects
(Street Fighter Alpha 3's sound program with Final Fight's music and effects put in), three players, a palette of
each player's own, more sprites and no flicker, a faster CPU, a settings screen kept in EEPROM, random or original
enemy colours and names, friendly fire and "click-in" damage on or off, extra enemy health with three players, the
Rolento and Hollywood invincibility bug fixed, and attract demos re-recorded for three players.

Its 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port. What the
program expects of the board is code written for this project, not an emulator: the CPS-2's video (its objects among
the scroll screens, as its layer control and its object priority order them), its inputs for three players, its EEPROM,
and QSound.

- **Three players at once**, each with a keyboard layout or a gamepad of their own, with **Attack** and **Jump**.
- **Play options**: free play, straight to the title screen, and start at any stage (Stages 1–6 or Bonus 1–2).
- **Alternative modes**: attract mode with selectable shows (everything, story only, demonstrations only with AE's
  three-player one, or the title & profiles), score attack (player 1 alone, one credit, continues off, the best score
  kept), and a stage viewer covering all 18 areas.
- **Board settings**: Final Fight's DIP switches, which AE keeps on its settings screen, on the Board page
  (Difficulty 1 & 2, Lives, Bonus life, Continue, Demo sound, 2 coins to start); each as the board is set unless
  chosen, taken when the board starts and after the test menu, the settings screen's own record left as it is. AE's
  own settings (friendly fire, palettes, names, enemy health, sound fonts) are on its settings screen, in the game's
  test menu (the in-game menu's, or F2).
- **Custom soundtrack**: your own music files in place of the board's ([how](../../docs/SOUNDTRACK.md)), for AE's
  title and Final Fight's 19 pieces (`music.cpp`).
- **Cheats**: infinite health, infinite lives, and infinite time.

## The ROM set

Make it with the installer, from your own sets:

1. Install a Java 17 runtime, and copy the [installer](https://github.com/originalgrego/FinalFightAE-CPS2-Installer)
   to a folder of its own (on Windows, at the root of a drive: `C:\ffaeinstaller`).
2. Start `FinalFightAE-CPS2-Installer.jar`, choose your `ffight.zip` and your `sfa3.zip`, and click **Patch**. The
   files are recognised by their checksums: a merged or split set works, but `ffight` must be the World version
   (`ffe_43.12h`), and the Alpha 3 set must have `sz3.01` and `sz3.02`.
3. Show the launcher `results\mame\ffightae_cps2.zip` (or, for a build of your own, put it in `rom\ffightae\`).

The set's files and checksums are in [game.cfg](game.cfg): your installer's result must match them, which it does when
your two sets are the ones above.

On macOS and Linux the installer (as of its current master) writes the patched files beside the patches (`ips/*.bin`)
instead of over the originals, so its result comes out unpatched. Check your zip's checksums against game.cfg.

## Not done yet

- The music: six pieces were heard asked for where their names say (the title, player select, stages 1, 3 and 5, the
  bonus stage); the others are named as Final Fight numbers them, and not heard on AE yet.
- The stage viewer shows each area within its own limits, but away from an area's first screen some of the floor and
  the far layer can be blank or another part of the map, as in Final Fight's: the game fills its maps in as a game
  goes on, and the viewer only moves the camera.
- The picture is drawn from the port's model of the board's video chips, not yet from the game's own drawing code.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the addresses in its sources are numbers. Final Fight
Anniversary Edition itself is Arcade Atavism's ([patreon.com/arcade_atavism](https://www.patreon.com/arcade_atavism)).

[PROGRESS.md](PROGRESS.md) has how it was made and what is known of the game's memory.
