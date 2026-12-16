# Measuring input latency

How the port's input latency is measured, so that anyone (a person or an agent) can measure it again the same way
and compare. Three tools, from the cheapest to the closest to what a player feels. The plan they serve is
[plans/LOW-LAG.md](plans/LOW-LAG.md). The results so far are at the end.

| Tool | What it measures | Needs |
|---|---|---|
| `tools/latency/lag_search.sh` | The game's own lag in frames: from a press to the first picture that shows it | Headless, any system |
| `tools/latency/check_sooner.sh` | That an option showing the picture sooner leaves the game the same and shows the board's next picture | Headless, any system |
| `tools/latency/check_own.sh` | That such an option can be each player's own online: the state two machines compare the same with it on and off | Headless, any system |
| `tools/latency/probe.sh` | Press to screen in milliseconds on a Mac: the game, the port, VSync and the compositor | A Mac, its screen for a few minutes |

None of them measure the controller, USB or the TV. For those, film the stick and the screen together at 240 fps, or
use a photodiode on the screen driven by a microcontroller that presses the button.
Both are planned, not built.

Run them from the repository's top, after `make GAME=<id>` (the tools use `build/<id>/<id>` and `rom/<id>`; `BIN=`
and `ROM=` choose others, such as the installed app's program). Each game needs a `games/<id>/movies/corners.txt`
that starts training with `training_start`; the fighting games have one (`MOVIE=` takes another game's, for a set that
has none, such as Vampire Savior Definitive with Vampire Savior's).

## 1. The game's lag in frames: `lag_search.sh`

```sh
tools/latency/lag_search.sh ssf2t "" one_frame_less
```

Each argument after the game is a set of features (`""` is the game's defaults; `one_frame_less,run_ahead=1` is two).
For each set it runs the port's own lag search (`Port::LagMeasure`, the one behind the Input lag readout) headless in
a training fight, for three presses: light punch, down (a crouch) and right (a walk). `CPS2RECOMP_LAG_PRESS=<hex>`
chooses the press; the bits are `machine/machine.h`'s.

The search saves the state, runs a few frames ahead twice (once with the press, once without), and counts the frames
until the two pictures differ. It does that five times and prints each try. The first tries can be a frame more, while
the fight is still settling, and a try that lands in the middle of a move can be far more (the 7 and 8 in Vampire
Savior's table below). Read the tries that agree.

It counts game frames only. It knows nothing of the time within a frame, of VSync or of the screen.

## 2. Does the picture come sooner and stay exact: `check_sooner.sh`

```sh
IGNORE=FF805C-FF807D,FF8FF6-FF8FF7 tools/latency/check_sooner.sh ssf2t
```

For an option that shows each frame's picture sooner, such as One frame less, it checks three things. All of them come
from two headless runs of the same movie, one without the option and one with it:

1. **The game is the same.** Work RAM and object RAM are compared byte for byte at frames 1500, 2000 and `FROM`. An
   option that only changes the picture must change nothing here, except the values it is meant to change: `IGNORE`
   lists those (hex ranges). One frame less changes the scroll values the game keeps for the next vertical blank; each
   game's `src/early_picture.cpp` names them, and the script's header lists them.
2. **The picture is the board's next one, frame by frame.** For each frame N from `FROM` (default 3000) for `COUNT`
   frames (default 40), it counts how many pixels with the option on are apart from the board's picture of frame N+1
   (what it should show) and of frame N (what the board shows then), using `tools/latency/frames.py sooner`.
3. **How many whole frames are exactly the board's next picture,** over the whole fight, from picture hashes.

What stays apart is what the game puts straight into the board's video memory or its palette between vertical
blanks: tile animations, the floor's row scroll table, palette cycling. The board shows those at once, so nothing can
show them a frame sooner, and the option shows them when the board does. So the share of exact frames depends on the
stage: a stage with a lot of animation in its tiles, or a fighter whose glow cycles the palette, is never exact as a
whole frame. Sprites and scrolling should be.

### Each player's own: `check_own.sh`

```sh
tools/latency/check_own.sh ssf2t
```

One frame less is each player's own online and in match replays, so one side can have it on and the other off. That
holds because the state the two machines compare (`Port::StateHash`, as online play has it: no picture, no sound side)
leaves out what the option changes: the work RAM the game marks as only the picture's (`Game::pictureOnlyRam`, the
IGNORE ranges below) and the CPS-A's registers (`Game::pictureOnlyRegisters`), which the game can only write. The
check runs the corners movie twice, off and on, for `FRAMES` (6000 unless said), and wants that hash the same at
every frame. `FEATURE=slowdown=1` (an option that changes the game's timing) must fail it. For a real match with one
side on: `HOST_FEATURES=one_frame_less GAME=<id> tools/check_online.sh 6000` (or `JOIN_FEATURES`).

## 3. Press to screen on a Mac: `probe.sh`

```sh
STAGE=1 tools/latency/probe.sh ssf2t "" one_frame_less
```

It opens the game's window and presses keys in it, so **it takes over the screen**. Ask before running it on someone's
Mac. It runs one game window at a time; don't run it while other heavy jobs run, both because they change the timing
and because too many game windows at once have hung this Mac's WindowServer. The terminal it runs from needs Screen
Recording and Accessibility permission (System Settings > Privacy & Security).

1. **A fight:** `corners.txt` with `training_start`, run headless to `STATE_FRAME` (default 2050, both fighters
   standing apart in Super Turbo), and saved. `STAGE=n` picks the Stage feature's choice for it. A stage with little
   moving behind the fighters is best; Super Turbo's 1 is Ryu's.
2. **The box:** a light punch in that fight is shot frame by frame, and `frames.py box` finds an 8x8 box the punch
   changes and nothing else does (frames before the press with nothing changing in it). It prints the box and the
   frame the punch first shows in it.
3. **The presses:** for each set of features, the game is opened in a window on that fight. `tools/latency/probe.swift`
   presses A (light punch on the port's keyboard) `PRESSES` times (default 120) at random moments 0.55 to 0.8 s apart,
   so the presses land evenly through the frame. It times each press from the key event to the first frame of the
   window in which the box has changed, as the compositor showed it (ScreenCaptureKit's `displayTime`). Keys go out
   only while the game's window is in front.

It writes each press's time to `work/<id>/latency/<set>.csv` and a summary line per set (mean, median, the fastest
and slowest). `<set>-shot.png` is the first frame captured, with the box drawn in magenta: look at it if the numbers
look wrong.

The spread within a set, about 10 ms either way, is where in the game's frame the press lands. With 120 presses the
mean is good to about 2 ms. Compare sets measured one after the other on the same machine and settings, and measure
the first set again at the end, to see that nothing drifted.

The window must show the game's picture at 4:3 below its title bar, as the port's window does by default (no bezels
or side art beside it). The probe works out the box's place from the window's size.

## Adding One frame less to a game

One frame less (the Game page's Input latency page) shows the sprite list the game has just finished at the vertical
blank, instead of a vertical blank later when the game hands it over, and lets the scroll values the game keeps for
the next vertical blank be worked out now. It needs, per game:

1. **The double buffer.** Find the sprite pass's flip: a write that switches the object bank (CPS-2: 8040E0, often a
   byte the game keeps and hands over in its vertical blank interrupt) or the object base (CPS-1: CPS-A's first
   register, 800100). `--watch-writes 8040E0-8040E1` (or `800100-800101`) with `CPS2RECOMP_WATCH_REPORTS=100000` shows
   who writes it and how often; `work/<id>/program.lst` shows the code around it. Note what tells you a list is
   finished and not yet handed over (Super Turbo's FF82C8, Vampire Savior's FF8095), and where the bank to hand over is
   kept.
2. **`Machine::objectBankShown`.** The game's function returns, at the vertical blank, the bank (CPS-2) or the object
   base register's value (CPS-1) to take the list from, or -1 for the board's own. The board model and the native
   video both take it from there (`machine/machine.cpp`, the CPS-2 and the CPS-1 latch).
   Can the game write that list again before the vertical blank? A CPS-2's can't (it only reaches the bank the board
   isn't showing, so the list taken is the one the board shows next). A CPS-1's list is in video RAM: at Turbo speed
   Hyper Fighting's second sprite pass of a frame writes over the list the first one finished, and a fighter was drawn
   cut in two. There, keep each finished list as its pass ends and give it through `Machine::objectListShown`
   (`games/ssf2t/src/early_picture.cpp`). Check a fast two-player fight, not only the training movie.
3. **The kept values.** Find what the vertical blank's interrupt writes to the scroll (and layer base, palette base)
   registers from values it kept the vertical blank before, and where it works them out from the cameras. Add a watch
   (`AddWatch`, and the address in game.cfg's `watches`) before the writes, which works them out from the cameras now,
   with the game's own sums. A watch starts no new block of translated code and charges no time, so the game's timing
   is the board's. An address that already has a hook can't also take a watch: use the next instruction. Nor can one that game.cfg's
   `video_writes` names: the video's own watch goes there after the game's and replaces it, without a word (an address
   holds one watch). Check the list, and prove each watch runs (a temporary print, removed before committing).
4. **Mark what it changes:** `TheGame().pictureOnlyRegisters = true`, and each range of kept values (the IGNORE below)
   in `TheGame().pictureOnlyRam`, in order, so that the option is each player's own online.
5. **Check it:** `lag_search.sh` should show a frame less for each press; `check_sooner.sh` should show the game the same
   but for the kept values, and only animations or palette cycling apart; `check_own.sh` should find every frame the
   same; `tools/check_rollback.sh` with `FEATURES=one_frame_less` should pass. Then measure it with `probe.sh`.

Where each game's code is, and the `IGNORE` ranges for `check_sooner.sh` (the kept values; "none" where the game works
the same values out again after its writes, so its memory is the same without IGNORE):

| Games | Code (`src/early_picture.cpp` of) | Places from | IGNORE |
|---|---|---|---|
| Super Turbo, its USA set, Super | `games/ssf2t` | each `family.h`: `kEarlyFrameService`, `kEarlyFlipScreen`, `kEarlySplitShift` | FF805C-FF807D and the split's copy (Super Turbo FF8FF6-FF8FF7, Super FF8EF6-FF8EF7) |
| Hyper Fighting (and CSL, CSLR), Champion Edition (3 sets) | `games/ssf2t` | `family.h`, and `kEarlyListBase`: the CPS-1 object base FF8026, flipped by `bchg #7,0x27(a5)` | FF805C-FF8071 |
| World Warrior | `games/ssf2t` | `family.h`; base FF802A; `kEarlyShift` 4 (its cameras and kept values sit 4 bytes on); the frame service is the subroutine at 001736, which writes the registers before it works the new values out | FF8060-FF8075 |
| Hyper Street Fighter II | `games/hsf2` (no stars) | the file | FF8054-FF806D |
| Vampire Savior, Definitive, Vampire Savior 2, Vampire Hunter 2, USA | `games/vampire_savior` | each `family.h`: `kEarlyWriteBases`, `kEarlyFrameService` (the same places in all five) | FF8040-FF8057 |
| Night Warriors, Vampire Hunter (Japan), Darkstalkers (and Japan) | `games/nwarr` (an older engine: the pass counts itself in a byte the interrupt clears) | each `family.h` | none |
| Alpha, Alpha 2 (and the Zero 2 sets), Alpha 3 (and Zero 3 Japan) | `games/sfa`, `games/sfa2`, `games/sfa3` | the files; the Japanese and Asian sets' places in their `family.h` | FF8040-FF8057 (Alpha: FFAF50-FFAF67) |
| X-Men: COTA, Marvel Super Heroes, XvSF, MSHvSF, MvC (and their Japanese sets) | `games/xmcota`, `msh`, `xmvsf`, `mshvsf`, `mvsc` | the files; the Japanese sets' places in their `family.h` | none |
| Super Gem Fighter Mini Mix | `games/pocket_fighter` | the file | FF8044-FF805B |
| Cyberbots (and Japan) | `games/cybots` | the file | FF804C-FF8057,FF805A-FF8065 |

Not done: the Slam Masters games (left out on purpose) and the games that aren't fighting games.

## Traps

- **The picture is not the board model's.** By default the picture is drawn by the native video from the game's own
  writes (docs/NATIVE_VIDEO.md), not by `video/video.cpp`. A change to the board model's latch alone changes nothing
  you can see; change both, and check with `--video board` as well as without.
- **The Input lag readout is in the picture.** Its numbers differ between two runs whose lag differs, so pictures
  compared with it on never match. The tools compare with it off.
- **EEPROM.** A CPS-2 run writes its EEPROM file when it ends, and the next run reads it. Two runs sharing one EEPROM
  file are not the same game. The tools give every run a new file.
- **Compare full runs.** Compare runs that both start from power-on with the same movie. Pictures from two save states
  saved by separate runs did not agree, even where full runs did.
- **The screen.** The probe needs the game in front for minutes. Run one game window at a time, at normal priority, and
  nothing heavy beside it.

## Results

### 2026-12-08: One frame less (PR #680)

On the Mac mini, with the window on an LG TV at 120 Hz, using the game's default settings (VSync on, no run-ahead, no
early frame), in training, with a light punch, built from PR #680's branch. The lag search's game frames are the same
on every system; the milliseconds are this Mac's. Each probe set is 120 presses. The game was run off, then on, then
off again, to show nothing drifted.

| Game | Lag search, punch / crouch / walk (frames) | Press to screen, mean (median) | Saved |
|---|---|---|---|
| Super Turbo, off | 3 / 3 / 3 | 65.3 ms (66.6), again 65.2 ms (67.0) | |
| Super Turbo, on | 2 / 2 / 2 | 48.6 ms (48.7) | 16.7 ms |
| Hyper Fighting, off | 3 / 3 / 3 | 64.1 ms (64.8), again 63.5 ms (64.3) | |
| Hyper Fighting, on | 2 / 2 / 2 | 46.4 ms (47.4) | 17.4 ms |
| Vampire Savior, off | 3 / 3 / 3 | 50.4 ms (49.7), again 50.6 ms (50.1) | |
| Vampire Savior, on | 2 / 2 / 2 | 33.4 ms (32.9) | 17.1 ms |
| Vampire Savior Definitive, off | 3 / 3 / 3 | not probed | |
| Vampire Savior Definitive, on | 2 / 2 / 2 | not probed | |
| Super Gem Fighter Mini Mix, off | 3 / 3 / 3 | not probed | |
| Super Gem Fighter Mini Mix, on | 2 / 2 / 2 | not probed | |
| Cyberbots (and Japan), off | 3 / 3 / 3 | not probed | |
| Cyberbots (and Japan), on | 2 / 2 / 2 | not probed | |
| Hyper Fighting CSL / CSLR, off | 3 / 3 / 3 | not probed | |
| Hyper Fighting CSL / CSLR, on | 2 / 2 / 2 | not probed | |
| Super Turbo (USA, ssf2tur1), off / on | 3 / 3 / 3, 2 / 2 / 2 | not probed | |
| Super Street Fighter II, off / on | 3 / 3 / 3, 2 / 2 / 2 | not probed | |
| Champion Edition (sf2ce, sf2cej, sf2cejc), off / on | 3 / 3 / 3, 2 / 2 / 2 | not probed | |
| World Warrior, off / on | 3 / 3 / 3, 2 / 2 / 2 | not probed | |
| Hyper Street Fighter II, off / on | 3 / 3 / 3, 2 / 2 / 2 | not probed | |
| Vampire Savior 2, Vampire Hunter 2, Vampire Savior USA, off | 3 / 3 / 3 | not probed | |
| Vampire Savior 2, Vampire Hunter 2, Vampire Savior USA, on | 2 / 2 / 2 | not probed | |
| Night Warriors (and Japan), off | 3 / 3 / 3 | not probed | |
| Night Warriors (and Japan), on | 2 / 2 / 2 | not probed | |
| Darkstalkers (and Japan), off | 3 / 3 / 3 | not probed | |
| Darkstalkers (and Japan), on | 2 / 2 / 2 | not probed | |
| Street Fighter Alpha, off | 3 / 3 / 3 | not probed | |
| Street Fighter Alpha, on | 2 / 2 / 2 | not probed | |
| Street Fighter Alpha 2, off | 3 / 3 / 3 | not probed | |
| Street Fighter Alpha 2, on | 2 / 2 / 2 | not probed | |
| Zero 2 Alpha (Asia, Japan) and Zero 2 (Japan), off | 3 / 3 / 3 | not probed | |
| Zero 2 Alpha (Asia, Japan) and Zero 2 (Japan), on | 2 / 2 / 2 | not probed | |
| Street Fighter Alpha 3 and Zero 3 (Japan), off | 3 / 3 / 3 | not probed | |
| Street Fighter Alpha 3 and Zero 3 (Japan), on | 2 / 2 / 2 | not probed | |
| X-Men vs. Street Fighter (and Japan, Japan 960910), off | 3 / 3 / 3 | not probed | |
| X-Men vs. Street Fighter (and Japan, Japan 960910), on | 2 / 2 / 2 | not probed | |
| Marvel Super Heroes vs. Street Fighter (and Japan), off | 3 / 3 / 3 | not probed | |
| Marvel Super Heroes vs. Street Fighter (and Japan), on | 2 / 2 / 2 | not probed | |
| Marvel vs. Capcom, off | 3 / 3 / 3 | not probed | |
| Marvel vs. Capcom, on | 2 / 2 / 2 | not probed | |
| Marvel Super Heroes (and Japan), off | 3 / 3 / 3 | not probed | |
| Marvel Super Heroes (and Japan), on | 2 / 2 / 2 | not probed | |
| X-Men: Children of the Atom, off | 3 / 3 / 3 | not probed | |
| X-Men: Children of the Atom, on | 2 / 2 / 2 | not probed | |

Probes: `STAGE=1 tools/latency/probe.sh ssf2t "" one_frame_less ""`, the same for `sf2hf`, and
`tools/latency/probe.sh vampire_savior "" one_frame_less ""`. Vampire Savior's punch reaches the screen about 15 ms sooner
than Super Turbo's at the same 3 game frames, for a reason not yet looked into.

`check_sooner.sh` with it on: the game is the same in each (work RAM and object RAM byte for byte, but for the kept
scroll values). How much of the picture is the board's next one:

| Game | Fight frames exactly the board's next | Of 41 frames at the corner | Pixels apart from the next, on average |
|---|---|---|---|
| Super Turbo | 40% | 32 | 120 of 86016 (1789 from the board's own) |
| Hyper Fighting | 69% | 39 | 84 (1336) |
| Hyper Fighting CSL | 45% | 40 | 45 (1335) |
| Hyper Fighting CSLR | 45% | 35 | 101 (1484) |
| Vampire Savior | 0% | 0 | 917 (3581) |
| Vampire Savior Definitive | 0% | 0 | 917 (3581) |
| Super Turbo (USA) | 40% | 27 | 219 (2074) |
| Super Street Fighter II | 35% | 34 | 88 (3738) |
| Champion Edition (and its two Japanese sets) | 65% | 41 | 0 (3749) |
| World Warrior | 53% | 35 | 29 (4491) |
| Hyper Street Fighter II | 69% | 41 | 0 (1452) |
| Vampire Savior 2 / Vampire Hunter 2 | 0% | 0 | 988 (3705) |
| Vampire Savior USA | 0% | 0 | 1063 (3455) |
| Night Warriors / Night Warriors Japan | 100% | 41 | 0 (1095) |
| Darkstalkers / Darkstalkers Japan | 23% | 9 | 989 (1955) |
| Street Fighter Alpha | 97% | 37 | 81 (1150) |
| Street Fighter Alpha 2 | 56% | 21 | 107 (3404) |
| Zero 2 Alpha (Asia) | 55% | 21 | 107 (3572) |
| Zero 2 Alpha (Japan) | 67% | 21 | 123 (3553) |
| Zero 2 (Japan) | 70% | 24 | 85 (5161) |
| Street Fighter Alpha 3 | 39% | 18 | 345 (1120) |
| Zero 3 (Japan) | 37% | 19 | 328 (936) |
| Super Gem Fighter Mini Mix | 100% | 41 | 0 (1075) |
| Cyberbots, Cyberbots Japan | 100% | 41 | 0 (1796) |

In Vampire Savior the rest is Demitri's glow, whose colour the game cycles in the palette every frame; the fighters and
the stage are the board's next picture. Online, the rollback check passes with it on in Super Turbo, Hyper Fighting
Vampire Savior and Definitive, and in Vampire Savior 2, Vampire Hunter 2, the USA set, Night Warriors, Darkstalkers and
the two Japanese sets (`FEATURES=one_frame_less GAME=<id> tools/check_rollback.sh 6000`). In Vampire Savior 2, Vampire
Hunter 2 and the USA set the rest is the same glow (their lag search needs the same `MOVIE=`, the USA set has its own).
Night Warriors' every frame is the board's next picture exactly; in Darkstalkers the rest is the same kind of palette
cycling (a fighter's outline glow). Definitive's program
| X-Men vs. Street Fighter | 94% | 35 | 136 (2827) |
| X-Men vs. Street Fighter Japan, Japan 960910 | 99% | 41 | 0 (1942, 1934) |
| Marvel Super Heroes vs. Street Fighter, and Japan | 35% | 41 | 0 (1622) |
| Marvel vs. Capcom | 90% | 41 | 0 (967) |
| Marvel Super Heroes, and Japan | 91% | 38 | 190 (18558) |
| X-Men: Children of the Atom | 73% | 24 | 718 (17571) |

In Vampire Savior the rest is Demitri's glow, whose colour the game cycles in the palette every frame; the fighters and
the stage are the board's next picture. The Marvel games (the lag search's tries after the first agree; the first can be a frame more while the fight settles,
and one Children of the Atom try landed in a move and read 8) share Capcom's later engine, in three sets of sources:
X-Men vs. Street Fighter's (`games/xmvsf/src/early_picture.cpp`, with the Japanese sets' places in their `family.h`:
`kEarlyBases`, `kEarlyPalette`, `kEarlyModeFlag`), Marvel Super Heroes vs. Street Fighter's and Marvel vs. Capcom's (the
same code with their own variables; Marvel vs. Capcom's jump table names other indexes for the second and third way),
and Marvel Super Heroes' and Children of the Atom's, an older version of it. In all of them the interrupt's frame work
writes the layers' bases, the palette base and the scroll registers from values kept a vertical blank before, then
works out the next from the cameras; the option works them out first, and the same sums run again at the end of the
routine, so the game's memory after the interrupt is the same without any `IGNORE`. The watch cannot go on the routine's
own first instruction (it is in `video_writes`), so it is on the call to it. The percentage is over the whole run
from frame 1500, which includes the character select and the pictures before the fight: in Marvel Super Heroes vs.
Street Fighter the select screen's flashing background pattern (drawn straight into video memory) is a frame apart, so
the whole run reads 35% while the fight itself is exact (from frame 5500: 72% of the run, 101 of 101 frames exact in
the fight). The frames that are not exact in Marvel Super Heroes and Children of the Atom are their stages' own
animation (a sweeping light, water): Children of the Atom's moves along the stage at 5-frame steps. The tag modes
(`tag_team=2`) show the same two frames of lag. Rollback with the option on passes in all of them.

Online, the rollback check passes with it on in Super Turbo, Hyper Fighting
Vampire Savior and Definitive (`FEATURES=one_frame_less GAME=<id> tools/check_rollback.sh 6000`). Definitive's program
is Vampire Savior's at every place the option uses (its lag search needs `MOVIE=games/vampire_savior/movies/corners.txt`
and the vsav2 set beside it).

The Alpha games (2026-12-08): every game of them goes from 3 game frames to 2 for a punch, a crouch and a walk, and the
rollback check passes with it on in all of them. Alpha 2, Zero 2 Alpha (Asia and Japan) and Zero 2 (Japan) share Alpha
2's sources (`games/sfa2/src/early_picture.cpp`; Zero 2 (Japan)'s code is 4 bytes on from 001150 to the scroll registers'
writes, which its family.h's list says); Alpha 3 and Zero 3 (Japan) share Alpha 3's (`games/sfa3/src/early_picture.cpp`,
the same shift); Alpha has its own (`games/sfa/src/early_picture.cpp`: its layers' bases and scroll values are kept
elsewhere, FFAF50-FFAF66, and its object base is written at once, so the bank, the layers' bases and the scroll values
are what is held back). In Alpha 97% of the fight frames are exactly the board's next picture. Where Alpha 2 and Alpha
3 differ, it is a strip of the picture the game does not draw from sprites or the scroll values (Alpha 2: along the
floor, at the bottom of the stage; Alpha 3: the frames of the bars at the bottom of the picture, alternating every
other frame), so what is written straight into video memory or the palette, shown when the board shows it (not looked
into further). `check_sooner.sh` was run with `IGNORE=FF8040-FF8057` (Alpha: `FFAF50-FFAF67`); without it the game is
also the same at those frames, because the frame's work puts the same values back. Zero 2 Alpha (Asia and Japan) were
measured with Alpha 2's `corners.txt` (`MOVIE=games/sfa2/movies/corners.txt`; they have none of their own).
