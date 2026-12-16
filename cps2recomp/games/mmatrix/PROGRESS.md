# Mars Matrix: progress

## How it is made (2026-12-10)

- **The ROM set** `mmatrix` (USA 000412), the parent set. Two rows of graphics (eight 4 MB files: 13m 15m 17m 19m, then
  14m 16m 18m 20m), one button (the board's input test shows SHOT alone), Capcom's sound driver (translated, not
  rewritten).
- **The picture is horizontal**: a vertical shooter in the CPS-2's usual 384 x 224, as Giga Wing. Nothing is turned.
- **Other sets**: `mmatrixa` (Asia) and `mmatrixj` (Japan), both 000412, compared word by word with this set's program,
  deciphered and as on the chips (a word the same if it is in either): alike but for the vectors and the header as on
  the chips, the region byte at 11A5A8 (read by 11A42A) and three words of data at 15420A. Both are `other_set`, those
  words `online_words`. The Phoenix set is not taken.
- **Translated code**: `make explore` (no features: the sources came after): 3,827 entries, about 80,600 instructions,
  28 left to the interpreter (3 of them data a guess took for code); the sound program all translated (3,406
  instructions, 306 entries).

## What is known of the game (mmatrix.h has the names)

The game is Takumi's, but its code is not Giga Wing's. Its settings are read and written through small routines
(11A31C-11A428, a getter and a setter each, the test menu reaching them through tables at 153xxx-155xxx), and a game is
run by one object, the manager, always at FF4978 (FF009A holds its address).

- **Settings**: the record at FF00AE: +00 coin mode (0x12 free play), +01 chute, +02 continue (1 on), +03 monitor,
  +04 demo sound (0 off, 1 on, 2 half), +05 sound mode, +07 difficulty (0-7, shown 1-8; 2), +08 ships (1-6; 3). Found by
  stepping each option of the test menu with Right and reading the record. The difficulty and the ships are copied as
  the board starts (FF499C, FF499B: found by starting with other values and comparing); the coin mode and the continue
  are read where they are used.
- **Free play**: there is no flag of the game's own, as Giga Wing has; it reads the coin mode at 160538 (as Start is
  taken) and 1606B4 (as the coins are counted and the screens say FREE PLAY or CREDIT). The port answers 0x12 at the
  instruction after each call.
- **The manager's mode** (word, +1C, FF4994): 0 the board's start, 2 the show and waiting for Start, 4 a game's start
  (the lesson), 6 a stage played (and the continue), 8 between stages. Start during the logos and the story takes the
  board to its title (with credits or without): the port's "straight to the title" presses it once the show begins.
- **Credits**: word FF49A2 (16080E adds a coin's).
- **Players**: blocks of 0x26 bytes from FF49A4 (player 2 at FF49CA): +04 ships, +06 score (six BCD bytes, twelve
  digits), +10 experience (BCD word, EXP on the panel; the shot's LEVEL follows it), +18 the ship (an object), 0 while
  there is none. 160BD8 sets the ships at Start, 160C94 takes one at a loss.
- **The hit**: a ship's object has its place at +12 and +16, a hit word at +52 (FFFF when hit; 11E9E2 then blows it up and
  takes a ship) and a word at +80 that keeps it out of harm while not 0 (a new ship's first moments). 11EDE4 tests a 6 x 8
  box, 3 left and 4 up of the place, against the enemies' shots (their test calls 11EE2E on a hit), and 11EE58 an
  enemy's body (marking the hit at 11EE76). Found from the writes that set the ships' counter and the hit word.
  The place's height counts up from the picture's foot, as in Giga Wing (the ship at the bottom of the picture has
  +16 near 50): the drawn box is turned to the picture's rows (224 less), checked on the ship by eye.
- **Stage**: the word at FF0BA2, 0-5 (six stages). A game's start clears it (160126 → 14C402) and sets it with its
  pictures (160180 → 14C464, D0 = 0, where the port puts the stage wanted); 160322 counts it on after a stage, and after
  the sixth comes the ending (1602F6). 14C464 is also a viewer of the stages' pictures, driven by the controls, that
  nothing calls with D0 negative in play.
- **The boss's clock**: the seconds on the panel (BCD word, manager +7C, FF49F4), made by 1603EA, which each boss's code
  calls every frame or two while it is fought (found by its countdown on the panel, every 64 frames). The port watches
  the call: a boss is fought while it was made in the last 8 frames.
- **The enemies' hit boxes**: the shots are a ring of objects from the one FF000C points at (each a point, +8 across
  and +C up), which 36210 tests against a ship's box. The bodies are boxes in a grid in the video memory (900000: a
  word for each 32 x 32 square, links from 900202), cleared each frame at 31CD4 and filled by 119898; 1199FA tests a
  ship's place against its square's boxes, and 11EE58 counts one only when its object's byte +8 has bits 6 and 1 (the
  few enemies that hurt on touch, drawn as boxes; the rest, which a ship flies through, are drawn as a dot at the box's
  middle, the ships' own left out). Checked by drawing both from RAM dumps over pictures of the
  ladder movie (stage 1's boss's orbs, the bullets' heads).

## What the port adds

Free play (the coin mode read as free play's), straight to the title (the board's start run unseen and Start pressed
as the show begins), start at stage (160180), the cheats (invincibility by skipping the hit at 11EE2E and 11EE76;
infinite ships kept at two while a ship is in play), the Board page (difficulty and ships put in their copies before
every frame, the continue answered at 162772), and the shoot-'em-up modes of the toolkit's `shmup/` (training mode and
its aids, the hit boxes, score attack, caravan, boss rush, stage viewer, attract mode).

## Checks (2026-12-10)

- `make GAME=mmatrix check FRAMES=40000 MOVIE=games/mmatrix/movies/ladder.txt ARGS="--features free_play,invincible"`:
  translated code as the interpreter, two runs alike (the ladder movie reaches stage 4 at frame 34,145).
- `check-rollback` (three ways, 400 rollbacks each) and `check-online` (2,998 frames, names and chat, the match as an
  offline replay): pass, with every feature of the game's on; `check-online` with the joining side on `mmatrixj`
  passes too.
- `tools/audit.sh`: passes.
- By hand, headless: free play starts a game as the board's own does; invincibility keeps every ship through 8,000
  frames of made-up play, infinite ships keeps two; start at stage 4 begins in stage 4; straight to the title shows the
  title by frame 600, with free play and without; training mode at stage 3's boss reaches it unseen (frame 7,622) and
  the ship is open to harm from then on; boss rush reaches stage 1's boss; attract mode plays the show; score attack ends
  at its game over.

## Not done yet

- The stage viewer still draws the panel: its scroll screen is not found yet (`viewLayers` is the default, every one).
- The music's names (songs.txt), the side
  art's pictures, `video_writes` for the native video, a versus movie for two players, `check-blocks`, `check-sound`.
- Nobody has played it by hand: not the controls' feel, not the modes in a window (headless runs only), not the sound
  (never listened to), not online play between two machines.
