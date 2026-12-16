# Captain Commando: progress

## How it is made

- **The ROM set**: `captcomm` (World 911202, the parent set). No key file. Its program is two files of words and a pair of
  byte-wide ones, joined with `+`.
- **The board**: classic CPS-1 (`cps1-classic`, a 10 MHz 68000, YM2151 + OKI MSM6295) with a CPS-B-21 whose multiplier is at
  other registers than the chip's own (`mult=`), and players 3 and 4 on the C-board (`in34=`).
- **Timing**: the CPS-1's rules, as [docs/TIMING.md](../../docs/TIMING.md) has them. They were measured on 12 MHz boards; nobody has published
  a 10 MHz board's numbers.

## What was checked

- `make check` over the ladder movie (40,000 frames, one player, stage 1 into stage 2), the four-player movie (12,000)
  and the stage viewer (4,000); `check-blocks` over the ladder; `check-rollback`; `check-online`.
- The native renderer against the board's (`--video check`): no difference over the ladder movie, nor over 6,000 frames of four
  players in widescreen. Work RAM is the same with widescreen on and off after 40,000 frames.
- All nine stages start; every choice of the Board page gives the board the value it should.
- Choose any character (`src/select.cpp`): `check` and `check-blocks` over `movies/select.txt` (12,000 frames), `check-rollback`
  and `check-online` with it on; looked at in pictures: the select with four, coming in late, continuing (in the panel and after
  the star), coins, widescreen, score attack. Off, the ladder (15,000 frames) and versus (12,000) are as before it, frame for frame.
- **Not checked**: a play from start to end, by hand or not; the ending; the sound by ear.

## What is known of the game (`src/captcomm.h`)

- `A5 = FF8000`. The program is a set of tasks, each waiting for its frames (000DD2). The game's own: `FF806C` not 0.
- **Game step** `FFA800`: 2 set up, A play. **Attract show** `FFA806`: 4 story and title, 6 demonstrations, 8 four
  players, A ranking; hooked where it picks its part (002D06).
- **Stage** `FFA8CE` (0-8), **area** `FFA8D0`; a game begins at 005216.
- **Players**: four `100`-byte records from `FFA994`: `+00` in play, `+02` state, `+3C` health (full 48), `+A0` character,
  `+E0` score (BCD), `+E8` lives.
- **Cabinet** `FFA8C1` (bank B's top bits): 0 and 1 (two, three players) have the player select (00F5EE) and a choice in the
  panel on coming in or continuing (panel step `+EA` = 2: 00611A, 006160); 2 (four) has a start screen (00FAF4) and each place's
  own character. The select has cursors for three; the palette after the third's is there, a pink one, and nothing used it.
- **Characters given out**: `FFED5C` played, `FFED60` shown, four bytes each; kept only by the smaller cabinets.
- **Clock**: `FFF878` (BCD), the second's frames `FFF876`.
- **Camera** (scroll 2) `FFE994`: across `+0A`, up `+0E`, this frame's moves `+1C` and `+20`, the part's script's step `+5C`.
  The scripts (01C068) say the column a part ends at; 01D45A holds it for a wave until `FFF833` is set. Scroll 3's is at `FFE9F4`, and goes by
  the first one's moves as well as its place.
- **Sound**: the song table is at `1106` of the sound program. A stage's tune is 81 + the stage, its second one 93 + the stage.

## Known faults

- Stage viewer, going back to the left: a speck (32 by 8 pixels) at the bottom edge in stage 1 for a moment, and a strip of the
  grass's fringe missing in stage 2's first part.

## Next

- A model viewer, as Cadillacs and Dinosaurs, The Punisher and Alien vs. Predator have.
- Names for six tunes not met in play yet (`theme_8a`, `theme_8d`, `theme_8f`, `theme_90`, `theme_9e`, `theme_9f`).
- The USA set and the earlier dates: other programs. (Japan's 911202, `captcommj`, is an `other_set`: one byte differs, the region at 000E6B.)
