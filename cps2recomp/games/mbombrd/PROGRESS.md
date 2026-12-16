# Muscle Bomber Duo: progress

## How it is made

- **The ROM set**: `mbombrd` (World 931206). No key file. The program is four byte-wide pairs joined with `+` and two files of words. The
  graphics and samples are Slam Masters' own files.
- **The board**: CPS-1 with QSound, as Slam Masters', with another CPS-B-21 (MAME's CPS_B_21_QS5).
- **The sources** are Slam Masters' (`sources = slammast`): this game was made from its program, and `family.h` says where the places
  they name are here. `tools/portmap.py` placed 59% of Slam Masters' instructions; `tools/places.py` found 11 of the 12 places, and the
  title's (00F5A0, the first step of the object that draws the logo) was found in the listing.

## What was checked

- `make check` (interpreter against translated code) over the ladder movie (40,000 frames, one player with the cheats) and the two-player
  one (12,000 frames, a team match to its end and game over); `check-blocks` (58 million blocks); `check-release` (40,000 frames);
  `check-rollback`; `check-online`; `--video gpu-check` over 4,000 frames; `--video check` over 9,000 frames of a two-player match.
- Free play, each cheat and the skip, each in a run of its own; the skip leaves the same states (3,000 frames).
- Slam Masters after its sources were shared: the same states as before over 8,000 frames, with the features and without.
- **Not checked**: the one-player game to its end, three and four players, the ending; the sound by ear; any play by hand.

## What is known of the game

As Slam Masters' (`../slammast/src/slammast.h`), at `family.h`'s places: the main step `FFCAD4` (13 is a match), players in `FFA008`, the
wrestlers `FF8FFE`, `200` apart (`+7C` health, full FF), the clock `FFA00C`-`0F`, free play `FFA239`.

## Next

- The Board page, widescreen, the soundtrack's names and the modes: best made in Slam Masters' sources, for both games.
