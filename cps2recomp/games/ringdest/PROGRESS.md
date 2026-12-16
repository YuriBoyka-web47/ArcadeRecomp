# Ring of Destruction: progress

## How it is made

- **The ROM set**: `ringdest` (Europe 940902, in English; there is no USA set).
- **The board**: CPS-2, the sound driver 1.05A. The program is not the first two Slam Masters games' (`tools/portmap.py` found no
  common piece with Muscle Bomber Duo's), so it has sources of its own.

## What was checked

- `make check` (interpreter against translated code) over the ladder movie (40,000 frames, one player with the cheats) and the two-player
  one (12,000 frames); `check-blocks` over the ladder (248 million blocks); `check-release` (40,000 frames); `check-rollback`;
  `check-online`; `--video check` over the ladder (39,977 frames, none different); `--video gpu-check` over 6,000 frames.
- Free play, each cheat and the skip, each in a run of its own; the skip leaves the same states (3,000 frames).
- **Not checked**: the ending; the sound by ear; any play by hand.

## What is known of the game (`src/ringdest.h`)

- **Players in** `FF7323` (bits 0 and 1). **Credits** `FF726E`. **Free play**: the flag `FF7266`, set when the coin mode `FF7372` is 11 hex.
- **Wrestlers** `FF8000` and `FF8400`: `+2C` health (full 116 hex, knocked out below 0), `+2E` the bar shown, `+10` across the ring.
- **Damage** comes off at six places (`kDamage1`-`6`), found by write watches and in the listing.
- **Clock** `FF72CA` (decimal), `FF72CB` frames of the count, counted down at 0A1AC4.
- **The opening** is the task at 09C798; the title's words start in at 09DBC4. The attract show's parts are at 0038AE-003AAC.
- **The picture's edges**: the game puts a row of 24 black objects over the first eight lines and another over the last eight.
- The wrestlers may walk further apart than the picture is wide (476 pixels seen): both are then out of it.

## Next

- What every fighting game here has (docs/FIGHT.md): training mode, the modes, widescreen, colours, the Board page, the songs' names.
