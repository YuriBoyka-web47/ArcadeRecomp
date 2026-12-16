# Saturday Night Slam Masters: progress

## How it is made

- **The ROM set**: `slammastu` (USA 930713). No key file. The program is a file of words, two byte-wide pairs joined with `+`, and two
  more files of words.
- **The board**: CPS-1 with QSound (`board = cps1`, a 12 MHz 68000), as The Punisher's. Its Z80 reads the sound ROM as it is on the
  board, still enciphered, at F00000 (`RomSet::soundRaw`). Players 3 and 4 have a third button.

## What was checked

- `make check` (interpreter against translated code) over the two-player movie (12,000 frames: the mode select, a match to its end);
  `check-rollback`; `check-online`; `--video gpu-check` over 4,000 frames; `--video check` over 9,000 frames of the attract show and a
  14,000-frame match. `check-blocks` over the two-player movie (61 million blocks).
- **Not checked**: the one-player game to its end, the team battle, three and four players, the ending; the sound by ear; any play
  by hand; `check-release`.

## What is known of the game (`src/slammast.h`)

- **Main step** `FFCB40`: 0 the attract show, 1-12 the mode select to the entrance, 13 the match, 14-17 its result.
- **Players in** `FFA0C4` (bit 1 = player 1 to bit 4 = player 4). **Free play** `FFA2A5`.
- **Wrestlers** `FF90DA`, `200` apart: `+7C` health (full FF), `+7E` the bar shown. Health alone doesn't end a match: a worn-out wrestler
  has to be pinned.
- **Clock** `FFA0C8`-`CB`: minutes, tens, seconds, frames (from 31 hex).
- **Settings**: bytes `FF8D6A`, `FF8D6B`, `FF8D6D`, worked out at 00155E.

## Next

- The Board page (names from the test menu), widescreen, the soundtrack's names, side art, the modes and the versus features that suit
  a wrestling game.
