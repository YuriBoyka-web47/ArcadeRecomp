# Lowest lag: less input lag than the board

Testers in the HF Discord (2026-12-01) measured cps2recomp against FightCade. From a key press to the picture ready,
the recomp takes about 45 ms for a crouch and about 58 ms for a jab. FightCade takes about 61 ms and 75 ms, about one
frame more. The recomp is also steadier: 2 to 3 game frames each time, where FightCade varies from 2 to 4. That is why
the recomp at run-ahead 0 feels like FightCade at run-ahead 1.

The goal is a **Lowest lag** setting that makes a press show sooner than on the board with a CRT. It is never the
default. The default stays the board: its speed, its slowdown and its timing.

## Where the lag is

| part | what it is | on the board | today in the port |
|---|---|---|---|
| waiting for the game's read | a press waits for the frame that reads the controls | 0 to 1 frame, ½ on average | the same |
| the game's own frames | the game's logic, and the object list latched at the vertical blank (sprites drawn a frame after the game writes them) | 2 to 3 frames for SF2 (the input lag readout's number) | the same; run-ahead 1 or 2 hides them |
| the port's own time | the controls read to the picture handed to the screen | none | a few ms; with VSync on, up to a refresh of waiting, which the frame delay takes out (Windows full screen only) |
| the screen | scan-out, or the TV's processing | a CRT draws the line about ½ frame on average | the monitor's or TV's own lag |

## Parts

Each part is its own PR off main, done in this order. Each one is opt-in, or does nothing unless the player chooses
it.

### 1. Run-ahead: Auto, capped at the game's own lag

This is spelunkomp's #106 (`port/auto_ahead.h`, its docs/plans/AUTO-RUN-AHEAD.md), carried to cps2recomp.

- **The row:** Game > Run-ahead becomes Off, Auto, 1, 2 or 3 frames, and stays Off by default. It is kept by name, so
  a saved `run_ahead = 2` is still 2 frames.
- **How Auto chooses:** it picks 0 to 3 frames from the host's time per frame against the board's frame. It steps
  down at once when frames come late, and steps up slowly once the next level fits, the same thresholds as
  spelunkomp's.
- **The cap:** run-ahead never runs further ahead than it can hide: the game's own frames after the one a press first
  shows in, `Port::Lag::game - 1` (`Lag::game` is the frame the input lag readout finds a press first shows in, in a
  fight). That far ahead, a press shows in the very next picture. One frame more would skip the first frame of what
  the press does, the jump run-ahead is known for. The cap also applies to a fixed choice: 3 frames on a game that
  answers in 3 runs 2. Online the same: the frames ahead run with the delayed controls, so the delay is never hidden.
  - The readout's search must run even when the readout is hidden, once a fight starts.
  - Until it has found the number, Auto runs at most 1.
- **Online:** each player's own run-ahead already works (protocol 16). Auto is allowed online, capped the same way.
  Rollbacks take their share of the host's time, so the controller counts them.
- **The lag readout:** it reads `RUN-AHEAD AUTO -N`.
- **Checks:** the auto_ahead unit test and the run-ahead settings test carried over. A state hash a frame, with and
  without Auto, must be the same (`--state-log`), so the game still runs exactly as without it.

### 2. The frame delay on every platform, and in a window

The frame delay needs to know when the screen refreshes (`RefreshClock` in recomp-common's `arcade_screen.cpp`).
Only Windows has one: `D3DKMTWaitForVerticalBlankEvent` on its own thread. Everywhere else it is a stub that never
says, so the delay turns itself off. A window is also left out on purpose: the system's compositor wants the picture
earlier than the refresh, by a time the refreshes don't say.

- **macOS:** a `CVDisplayLink` for the window's screen gives each refresh's time (its output time, on the host clock,
  turned into `SDL_GetTicksNS`). The drawable's `presentedTime` (`addPresentedHandler`) says when each picture really
  went up. The gap between the time a picture was handed over and the refresh it went up at gives the compositor's
  lead, measured instead of guessed (frame_delay.h's note: about 5 ms on macOS). That lead, plus a margin, lets the
  delay run in a window too.
- **Linux and the Steam Deck:** the first choice is `drmWaitVBlank` on the window's DRM device. It needs no DRM
  master: test it under gamescope (Game Mode) and on desktop X11 and Wayland. On Wayland, `wp_presentation` feedback
  gives the real present times, the same role as macOS's `presentedTime`. Where neither is there, the fallback is the
  phase of the swapchain's acquire returning under VSync (FIFO), which Soulcalibur II's 120 Hz phase lock already
  does (its PR #13).
- **Windows in a window:** DWM's `DwmGetCompositionTimingInfo` gives the compositor's own refresh times. With them a
  window gets the delay too.
- **Android:** `AChoreographer` frame callbacks. Lowest priority.
- **VSync off (the default):** frames are paced by the board's clock and shown as soon as made. The controls are
  already read just before each frame there. The open question is how much the compositor holds a picture in a
  window on macOS, where IMMEDIATE isn't offered. Measure it, then decide whether Lowest lag should turn VSync on with
  the delay.
- **The readout:** the input lag readout's port time already runs to the refresh where the refreshes are followed.
  With part 2 it does so on every platform.
- **Checks:** frame_delay_test.cpp grows cases for a compositor lead. Each platform logs the delay it worked out and
  the refreshes missed, the same lines Windows logs.

### 2b. Early frame (done)

The board reads the controls once a frame, so a press waits up to 16.7 ms (8 on average) for the next read, on the
board and in the port alike; run-ahead can't take that wait away. **Early frame** (Game page, off by default) starts
the next frame as soon as a press or a release comes, at most a frame early, the frames after it on the board's clock
(docs/FEATURES.md). What is pressed with it before the board's own read is added to the frame, which is run again, so moves
come out as on the board. Online it needs no change to the protocol: the early frame's controls are sent when the board would have read them.
Measured on the Mac (ssf2t, 120 Hz window, VSync off, press to the compositor's display time): 16.5 / 17.4 ms without
it, 10.1 / 10.7 ms with it. The same measurement found VSync off lower than VSync on at 120 Hz in a window
(18.6 / 23.3 against 26.1 / 27.0 ms): the frame delay had no room (work + margin + lead over a 8.3 ms refresh).

### 3. A Lowest lag choice

One row (Display, or the launcher's Display page): **Lowest lag**. It sets run-ahead to Auto, Early frame on, VSync
and the frame delay to whatever part 2 measured as lowest on this machine (on the Mac at 120 Hz in a window: VSync
off), and one frame in flight. The row's description advises
a screen's game mode and VRR. It does not touch the board's speed or slowdown. The README gets one line: less input
lag than the board, as an option.

### 4. Fewer frames than the board (optional, never default)

This part changes when the picture shows the game, not the game. It is allowed only as a choice that is off by
default (the user, 2026-12-01).

- **The object latch:** `Machine` copies the object list at the vertical blank (`Video::LatchObjects`, and
  `LatchObjectsCps1` on the CPS-1 boards). Drawing the newest list the game has written, instead of the copy, would
  show sprites a frame sooner at no processor cost, unlike run-ahead's 2 to 3 times.
  - Doing it on the board's side alone doesn't work (found while writing part 1): the game writes its scroll
    registers in the same vertical blank, so sprites from the newest list would sit a frame ahead of the stage.
  - **Reopened 2026-12-07: ssf2t-decomp takes a frame back on the game's side.** ilitirit-za/ssf2t-decomp (a
    hand-kept C++ decompilation of ssf2t 940223, BSD-3) has it as "Frame delay: Reduced" (its commit 9bd8af1,
    `runtime/include/game/frame_delay.h`, `src/system/frame_video.cpp`, `src/system/sprite.cpp`). What it found:
    the game itself holds a frame back. Its sprite pass writes into the object RAM bank the video isn't showing, and
    the bank is handed over (0x8040E0) only by the next vertical blank's interrupt, after the board has latched. The
    scroll values that interrupt writes are the ones it kept at the blank before, so the stage is a frame late too, by
    the same frame, and the two agree. Reduced hands over the bank, the row scroll base (0x804108) and the palette
    (0x804170, 0x80410A) as the sprite pass ends, and has the interrupt take the scroll values (the three layers', the
    row scroll's, the stars', Dee Jay's split shift) from the cameras as they are. Sprites and layers stay together;
    its claim is a full frame (16.8 ms) less: 2 frames for movement and 3 for attacks instead of 3 and 4. The game's
    logic and cycles are unchanged; work RAM matches but for the handover's own bytes over 20000 frames. Text sprites,
    tile animations and some palette fades keep the original timing.
  - **Done for Super Turbo, Hyper Fighting (and its CSL mods) and Vampire Savior (2026-12-08, PR #680):** "One frame
    less (experimental)" on the Game page's Input latency page, off by default and the host's online (each player's own
    since 2026-12-10: LATENCY.md, check_own.sh). A frame less in
    each (the lag search: 3 frames to 2 for a punch, a crouch and a walk), the game the same byte for byte but for the
    scroll values it keeps, rollback passes. How it works per game, how it is measured (the lag search, the window
    probe's milliseconds, the check of the picture against the board's next) and the results:
    [docs/LATENCY.md](../LATENCY.md). (A first try on 2026-12-07 changed only the board model's latch; the picture is
    drawn by the native video from the game's own writes by default, so it showed nothing.)
    - What the game puts straight into video memory or the palette between vertical blanks (the floor's row scroll
      table, tile animations, the flag, Vampire Savior's palette-cycled glows) is shown when the board shows it, so it
      can be a frame apart from the sprites and scrolling. Nothing is shown later than on the board.
    - Next: the other SF2 games, Vampire Savior's other sets (Definitive done: the same places), and
      the other CPS-2 games (each its own bank, flag and kept values: the steps in docs/LATENCY.md).
- **With run-ahead:** each frame the latch saves is one frame less that run-ahead has to run, so the cap in part 1
  counts what remains.
- **The game's read of the controls:** check in the sims where in its frame each game reads the controls. Most read
  in the vertical blank's interrupt. If a game reads them in its main loop late in the frame, nothing more is to be
  had there.
- **Checks:** with it off, the state hashes are today's. With it on, work RAM is the same but for the handover's own
  bytes (the bank, the kept scroll values) and the game's frames are the same; the CI checks run with it off.

### 5. Proof

- **The board's lag:** from press to picture, counted in the jtcps1 and jtcps2 sims (`cps2-reference`; NOFRAMES or
  the Mac freezes) for a jab and a crouch, in SF2 HF and in a CPS-2 fighter. This is the board's number to beat.
- **The port's lag:** the same presses, measured by the input lag readout with each part on, on Mac, the Deck and
  Windows.
- **The result:** a table in docs/LAG.md, with the testers' FightCade numbers beside it.

## Rules

- Nothing changes the default. The default run is the board's, and the CI checks prove it as now.
- No builds or installs on this Mac until the user says "build". Checks go to the fleet worker. Part 2 needs a game
  window on each platform to measure, so its measuring waits for that word.
- One PR per part. A Sonnet agent does the well-defined ports (part 1, the Linux and Windows clocks of part 2), and
  each PR gets an Opus review before it is handed over.
